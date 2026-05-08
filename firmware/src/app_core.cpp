#include "app_core.h"

#include <Arduino.h>

#include "app_config.h"
#include "app_state.h"
#include "ble_link.h"
#include "buttons.h"
#include "buzzer.h"
#include "hardware_io.h"
#include "line_control.h"
#include "motor_control.h"
#include "status_led.h"

namespace {

void printStartupBanner() {
  Serial.println("Starting 16-sensor line-following robot with BLE");
  Serial.println("===============================================");
}

void playStartupSequence() {
  for (int i = 0; i < 3; ++i) {
    digitalWrite(robot::kPowerLedPin, HIGH);
    digitalWrite(robot::kStatusLedPin, HIGH);
    robot::buzzer::start(2000 + (i * 500), 150);
    delay(200);
    digitalWrite(robot::kPowerLedPin, LOW);
    digitalWrite(robot::kStatusLedPin, LOW);
    delay(200);
  }
}

void printRuntimeHints() {
  Serial.println("Control modes:");
  Serial.println("1. BLE mode: connect through the web controller");
  Serial.println("2. Manual mode: use physical buttons");
  Serial.println("   - Press GPIO32 to advance the calibration sequence");
  Serial.println("   - Press GPIO19 at any time for emergency stop");
  Serial.println();
  Serial.println("Default tuning:");
  Serial.println("Kp: " + String(robot::state.settings.kp));
  Serial.println("Ki: " + String(robot::state.settings.ki));
  Serial.println("Kd: " + String(robot::state.settings.kd));
  Serial.println("Base speed: " + String(robot::state.settings.baseSpeed));
  Serial.println("Max speed: " + String(robot::state.settings.maxSpeed));
}

}  // namespace

namespace robot {

void resetControlState() {
  state.control.lastError = 0;
  state.control.integral = 0;
  state.control.speedChangeCounter = 0;
  state.control.straightLineCounter = 0;
  state.control.previousBaseSpeed = state.settings.baseSpeed;
}

void startRobotRun() {
  resetControlState();
  state.robot.robotRunning = true;
  state.robot.robotStatus = "RUNNING";
}

void stopRobot(const String& status, bool resetToIdle) {
  state.robot.robotRunning = false;
  stopAllMotors();
  resetControlState();
  state.robot.robotStatus = status;

  if (resetToIdle) {
    state.robot.currentMode = MODE_IDLE;
    state.buttons.button32PressCount = 0;
  }
}

void resetRobotToBleIdle() {
  stopRobot("IDLE");
  state.robot.currentMode = MODE_BLE;
}

void setupRobot() {
  Serial.begin(115200);
  delay(1000);

  printStartupBanner();

  initializePins();
  initializeMotorController();
  initializeSensorMux();
  ble::initialize();
  attachButtonInterrupts();

  playStartupSequence();

  state.robot.robotStatus = "READY";
  state.robot.currentMode = MODE_IDLE;

  printRuntimeHints();
  Serial.println();
  Serial.println("Robot ready.");
  Serial.println("Connect via BLE 'LineFollowing_Robot' or press GPIO32 to start.");
}

void loopRobot() {
  buzzer::update();
  processButtonEvents();
  updateLineFollower();
  ble::updateStatus();

  static unsigned long lastLedUpdate = 0;
  if (millis() - lastLedUpdate > kStatusLedRefreshIntervalMs) {
    updateModeLed();
    lastLedUpdate = millis();
  }

  delayMicroseconds(kLoopDelayUs);
}

}  // namespace robot
