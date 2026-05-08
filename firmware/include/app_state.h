#pragma once

#include <Arduino.h>

#include "app_config.h"

class BLEServer;
class BLEService;
class BLECharacteristic;

namespace robot {

enum RobotMode {
  MODE_IDLE,
  MODE_BLE,
  MODE_MANUAL_CALIBRATE_WHITE,
  MODE_MANUAL_CALIBRATE_BLACK,
  MODE_MANUAL_RUNNING
};

struct ButtonState {
  volatile bool button32Pressed = false;
  volatile bool button19Pressed = false;
  volatile bool button32StateChanged = false;
  volatile bool button19StateChanged = false;
  volatile unsigned long lastDebounceTime32 = 0;
  volatile unsigned long lastDebounceTime19 = 0;
  int button32PressCount = 0;
};

struct BuzzerState {
  unsigned long lastToggle = 0;
  unsigned long startTime = 0;
  unsigned long duration = 0;
  unsigned long halfPeriod = 0;
  bool state = false;
  bool active = false;
};

struct SensorState {
  int raw[kNumSensors] = {};
  int white[kNumSensors] = {};
  int black[kNumSensors] = {};
  int thresholds[kNumSensors] = {};
  bool digital[kNumSensors] = {};
  int linePosition = 0;
  bool lineDetected = false;
  int lastValidPosition = kDefaultSetpoint;
};

struct ControlSettings {
  float kp = kDefaultKp;
  float ki = kDefaultKi;
  float kd = kDefaultKd;
  int baseSpeed = kDefaultBaseSpeed;
  int maxSpeed = kDefaultMaxSpeed;
  int turnSpeed = kDefaultTurnSpeed;
  int boostSpeed = kDefaultBoostSpeed;
  int straightThreshold = kDefaultStraightThreshold;
  int boostEnableCount = kDefaultBoostEnableCount;
  int speedStep = kDefaultSpeedStep;
  int speedChangeDelay = kDefaultSpeedChangeDelay;
  int sensorThresholdOffset = kDefaultSensorThresholdOffset;
};

struct ControlRuntime {
  int lastError = 0;
  int integral = 0;
  int speedChangeCounter = 0;
  int straightLineCounter = 0;
  int previousBaseSpeed = kDefaultBaseSpeed;
};

struct RobotRuntime {
  bool bleClientConnected = false;
  RobotMode currentMode = MODE_IDLE;
  bool robotRunning = false;
  bool isCalibrated = false;
  String robotStatus = "IDLE";
};

struct BleRuntime {
  BLEServer* server = nullptr;
  BLEService* service = nullptr;
  BLECharacteristic* characteristic = nullptr;
};

struct AppState {
  BleRuntime ble;
  ButtonState buttons;
  BuzzerState buzzer;
  SensorState sensors;
  ControlSettings settings;
  ControlRuntime control;
  RobotRuntime robot;
};

extern AppState state;

}  // namespace robot
