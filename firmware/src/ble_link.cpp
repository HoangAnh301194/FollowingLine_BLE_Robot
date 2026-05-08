#include "ble_link.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

#include "app_config.h"
#include "app_core.h"
#include "app_state.h"
#include "buzzer.h"
#include "motor_control.h"
#include "sensor_array.h"

namespace {

bool canNotify() {
  return robot::state.robot.bleClientConnected && robot::state.ble.characteristic != nullptr;
}

void notifyJson(const String& payload) {
  if (!canNotify()) {
    return;
  }

  robot::state.ble.characteristic->setValue(payload.c_str());
  robot::state.ble.characteristic->notify();
}

void sendJsonDocument(DynamicJsonDocument& doc) {
  String jsonString;
  serializeJson(doc, jsonString);
  notifyJson(jsonString);
}

void processCommand(const String& jsonStr) {
  DynamicJsonDocument doc(1024);
  const DeserializationError error = deserializeJson(doc, jsonStr);

  if (error) {
    Serial.print("JSON parse error: ");
    Serial.println(error.c_str());
    robot::ble::sendResponse("ERROR", "Invalid JSON format");
    return;
  }

  String command = doc["cmd"].as<String>();
  command.toUpperCase();

  if (command == "GET_STATUS") {
    robot::ble::sendRobotStatus();
    return;
  }

  if (command == "SET_PID") {
    if (doc.containsKey("kp")) {
      robot::state.settings.kp = doc["kp"].as<float>();
    }
    if (doc.containsKey("ki")) {
      robot::state.settings.ki = doc["ki"].as<float>();
    }
    if (doc.containsKey("kd")) {
      robot::state.settings.kd = doc["kd"].as<float>();
    }

    Serial.printf(
        "PID updated: Kp=%.3f Ki=%.3f Kd=%.3f\n",
        robot::state.settings.kp,
        robot::state.settings.ki,
        robot::state.settings.kd);

    const String message =
        "PID parameters updated: kp=" + String(robot::state.settings.kp, 3) +
        ", ki=" + String(robot::state.settings.ki, 3) +
        ", kd=" + String(robot::state.settings.kd, 3);
    robot::ble::sendResponse("SUCCESS", message);
    return;
  }

  if (command == "SET_SPEEDS") {
    if (doc.containsKey("base")) {
      robot::state.settings.baseSpeed = doc["base"].as<int>();
    }
    if (doc.containsKey("max")) {
      robot::state.settings.maxSpeed = doc["max"].as<int>();
    }
    if (doc.containsKey("turn")) {
      robot::state.settings.turnSpeed = doc["turn"].as<int>();
    }
    if (doc.containsKey("boost")) {
      robot::state.settings.boostSpeed = doc["boost"].as<int>();
    }

    Serial.printf(
        "Speeds updated: Base=%d Max=%d Turn=%d Boost=%d\n",
        robot::state.settings.baseSpeed,
        robot::state.settings.maxSpeed,
        robot::state.settings.turnSpeed,
        robot::state.settings.boostSpeed);

    if (!robot::state.robot.robotRunning) {
      robot::state.control.previousBaseSpeed = robot::state.settings.baseSpeed;
    }

    robot::ble::sendResponse("SUCCESS", "Speed parameters updated");
    return;
  }

  if (command == "SET_ADVANCED") {
    if (doc.containsKey("straightThreshold")) {
      robot::state.settings.straightThreshold = doc["straightThreshold"].as<int>();
    }
    if (doc.containsKey("boostEnableCount")) {
      robot::state.settings.boostEnableCount = doc["boostEnableCount"].as<int>();
    }
    if (doc.containsKey("speedStep")) {
      robot::state.settings.speedStep = doc["speedStep"].as<int>();
    }
    if (doc.containsKey("speedChangeDelay")) {
      robot::state.settings.speedChangeDelay = doc["speedChangeDelay"].as<int>();
    }
    if (doc.containsKey("thresholdOffset")) {
      robot::state.settings.sensorThresholdOffset = doc["thresholdOffset"].as<int>();
    }

    Serial.println("Advanced parameters updated");
    robot::ble::sendResponse("SUCCESS", "Advanced parameters updated");
    return;
  }

  if (command == "START_CALIBRATION") {
    const String type = doc["type"].as<String>();
    if (type == "white") {
      Serial.println("BLE: starting white calibration...");
      robot::calibrateWhiteSensors();
      robot::ble::sendResponse("SUCCESS", "White calibration completed");
    } else if (type == "black") {
      Serial.println("BLE: starting black calibration...");
      robot::calibrateBlackSensors();
      robot::calculateThresholds();
      robot::ble::sendResponse("SUCCESS", "Black calibration completed");
    } else {
      robot::ble::sendResponse("ERROR", "Unknown calibration type");
    }
    return;
  }

  if (command == "START_ROBOT") {
    if (!robot::state.robot.isCalibrated) {
      robot::ble::sendResponse("ERROR", "Robot not calibrated");
      return;
    }

    robot::startRobotRun();
    Serial.println("BLE: robot started");
    robot::ble::sendResponse("SUCCESS", "Robot started");
    return;
  }

  if (command == "STOP_ROBOT") {
    robot::stopRobot("STOPPED");
    Serial.println("BLE: robot stopped");
    robot::ble::sendResponse("SUCCESS", "Robot stopped");
    return;
  }

  if (command == "RESET_ROBOT") {
    robot::resetRobotToBleIdle();
    Serial.println("BLE: robot reset");
    robot::ble::sendResponse("SUCCESS", "Robot reset");
    return;
  }

  if (command == "MANUAL_CONTROL") {
    const int leftSpeed = doc["left"].as<int>();
    const int rightSpeed = doc["right"].as<int>();

    robot::state.robot.robotRunning = false;
    robot::resetControlState();
    robot::setMotorSpeeds(leftSpeed, rightSpeed);

    Serial.printf("Manual control: L=%d R=%d\n", leftSpeed, rightSpeed);
    return;
  }

  if (command == "GET_SENSORS") {
    robot::readAllSensors();
    robot::ble::sendSensorData();
    return;
  }

  Serial.println("Unknown command: " + command);
  robot::ble::sendResponse("ERROR", "Unknown command");
}

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* server) override {
    (void)server;
    robot::state.robot.bleClientConnected = true;
    robot::state.robot.currentMode = robot::MODE_BLE;
    Serial.println("BLE client connected");
    robot::buzzer::start(2000, 200);
    robot::ble::sendRobotStatus();
  }

  void onDisconnect(BLEServer* server) override {
    robot::state.robot.bleClientConnected = false;
    Serial.println("BLE client disconnected");

    if (robot::state.robot.currentMode == robot::MODE_BLE) {
      robot::stopRobot("IDLE");
      robot::state.robot.currentMode = robot::MODE_IDLE;
    }

    server->getAdvertising()->start();
    Serial.println("BLE advertising restarted");
  }
};

class CharacteristicCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* characteristic) override {
    const std::string rxValue = characteristic->getValue();
    if (rxValue.empty()) {
      return;
    }

    const String receivedData(rxValue.c_str());
    Serial.print("Received: ");
    Serial.println(receivedData);

    processCommand(receivedData);
  }
};

}  // namespace

namespace robot {
namespace ble {

void sendResponse(const char* status, const char* message) {
  sendResponse(status, String(message));
}

void sendResponse(const char* status, const String& message) {
  if (!canNotify()) {
    return;
  }

  DynamicJsonDocument doc(512);
  doc["type"] = "response";
  doc["status"] = status;
  doc["message"] = message;
  doc["timestamp"] = millis();
  sendJsonDocument(doc);
}

void sendCalibrationProgress(const char* stage, int progress) {
  if (!canNotify()) {
    return;
  }

  DynamicJsonDocument doc(256);
  doc["type"] = "calibration_progress";
  doc["stage"] = stage;
  doc["progress"] = progress;
  sendJsonDocument(doc);
}

void sendRobotStatus() {
  if (!canNotify()) {
    return;
  }

  DynamicJsonDocument doc(1024);
  doc["type"] = "status";
  doc["mode"] = static_cast<int>(state.robot.currentMode);
  doc["running"] = state.robot.robotRunning;
  doc["calibrated"] = state.robot.isCalibrated;
  doc["status"] = state.robot.robotStatus;

  doc["pid"]["kp"] = state.settings.kp;
  doc["pid"]["ki"] = state.settings.ki;
  doc["pid"]["kd"] = state.settings.kd;

  doc["speeds"]["base"] = state.settings.baseSpeed;
  doc["speeds"]["max"] = state.settings.maxSpeed;
  doc["speeds"]["turn"] = state.settings.turnSpeed;
  doc["speeds"]["boost"] = state.settings.boostSpeed;

  doc["advanced"]["straightThreshold"] = state.settings.straightThreshold;
  doc["advanced"]["boostEnableCount"] = state.settings.boostEnableCount;
  doc["advanced"]["speedStep"] = state.settings.speedStep;
  doc["advanced"]["speedChangeDelay"] = state.settings.speedChangeDelay;
  doc["advanced"]["thresholdOffset"] = state.settings.sensorThresholdOffset;

  if (state.robot.isCalibrated) {
    doc["linePosition"] = state.sensors.linePosition;
    doc["lineDetected"] = state.sensors.lineDetected;
    doc["lastError"] = state.control.lastError;
  }

  sendJsonDocument(doc);
}

void sendSensorData() {
  if (!canNotify()) {
    return;
  }

  if (state.robot.isCalibrated) {
    state.sensors.linePosition = calculateLinePosition();
  } else {
    state.sensors.lineDetected = false;
    for (size_t i = 0; i < kNumSensors; ++i) {
      state.sensors.digital[i] = false;
    }
  }

  DynamicJsonDocument doc(2048);
  doc["type"] = "sensors";

  JsonArray rawSensors = doc.createNestedArray("raw");
  JsonArray digitalSensors = doc.createNestedArray("digital");
  JsonArray whiteCalibration = doc.createNestedArray("white");
  JsonArray blackCalibration = doc.createNestedArray("black");
  JsonArray thresholds = doc.createNestedArray("thresholds");

  for (size_t i = 0; i < kNumSensors; ++i) {
    rawSensors.add(state.sensors.raw[i]);
    digitalSensors.add(state.sensors.digital[i]);
    whiteCalibration.add(state.sensors.white[i]);
    blackCalibration.add(state.sensors.black[i]);
    thresholds.add(state.sensors.thresholds[i]);
  }

  doc["linePosition"] = state.sensors.linePosition;
  doc["lineDetected"] = state.sensors.lineDetected;

  sendJsonDocument(doc);
}

void initialize() {
  Serial.println("Initializing BLE...");

  BLEDevice::init(kBleDeviceName);

  state.ble.server = BLEDevice::createServer();
  state.ble.server->setCallbacks(new ServerCallbacks());

  state.ble.service = state.ble.server->createService(kBleServiceUuid);
  state.ble.characteristic = state.ble.service->createCharacteristic(
      kBleCharacteristicUuid,
      BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_NOTIFY);

  state.ble.characteristic->setCallbacks(new CharacteristicCallbacks());
  state.ble.characteristic->addDescriptor(new BLE2902());

  state.ble.service->start();
  state.ble.server->getAdvertising()->start();

  Serial.println("BLE initialized and advertising started");
  Serial.println("Device name: LineFollowing_Robot");
}

void updateStatus() {
  static unsigned long lastBleUpdate = 0;

  if (!state.robot.bleClientConnected || state.robot.currentMode != MODE_BLE) {
    return;
  }

  if (millis() - lastBleUpdate > kBleStatusIntervalMs) {
    sendRobotStatus();
    lastBleUpdate = millis();
  }
}

}  // namespace ble
}  // namespace robot
