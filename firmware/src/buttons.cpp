#include "buttons.h"

#include <Arduino.h>

#include "app_config.h"
#include "app_core.h"
#include "app_state.h"
#include "ble_link.h"
#include "buzzer.h"
#include "sensor_array.h"

namespace {

void blinkStatusLed(int count) {
  for (int i = 0; i < count; ++i) {
    digitalWrite(robot::kStatusLedPin, HIGH);
    delay(100);
    digitalWrite(robot::kStatusLedPin, LOW);
    delay(100);
  }
}

void clearButton32Event() {
  robot::state.buttons.button32Pressed = false;
  robot::state.buttons.button32StateChanged = false;
}

void clearButton19Event() {
  robot::state.buttons.button19Pressed = false;
  robot::state.buttons.button19StateChanged = false;
}

void IRAM_ATTR handleButton32Interrupt() {
  const unsigned long currentTime = millis();
  if (currentTime - robot::state.buttons.lastDebounceTime32 > robot::kButtonDebounceMs) {
    robot::state.buttons.button32Pressed = true;
    robot::state.buttons.button32StateChanged = true;
    robot::state.buttons.lastDebounceTime32 = currentTime;
  }
}

void IRAM_ATTR handleButton19Interrupt() {
  const unsigned long currentTime = millis();
  if (currentTime - robot::state.buttons.lastDebounceTime19 > robot::kButtonDebounceMs) {
    robot::state.buttons.button19Pressed = true;
    robot::state.buttons.button19StateChanged = true;
    robot::state.buttons.lastDebounceTime19 = currentTime;
  }
}

}  // namespace

namespace robot {

void attachButtonInterrupts() {
  attachInterrupt(digitalPinToInterrupt(kButtonGndPin), handleButton32Interrupt, FALLING);
  attachInterrupt(digitalPinToInterrupt(kButtonVccPin), handleButton19Interrupt, RISING);

  Serial.println("Button interrupts configured");
  Serial.println("  - GPIO32: main control (calibration and start)");
  Serial.println("  - GPIO19: emergency stop");
}

void processButtonEvents() {
  if (state.robot.currentMode == MODE_BLE) {
    if (state.buttons.button19StateChanged && state.buttons.button19Pressed) {
      clearButton19Event();
      Serial.println("Emergency STOP button pressed");
      stopRobot("EMERGENCY_STOPPED");
      buzzer::start(1000, 1000);

      if (state.robot.bleClientConnected) {
        ble::sendResponse("WARNING", "Emergency stop activated");
      }
    }
    return;
  }

  if (state.buttons.button32StateChanged && state.buttons.button32Pressed) {
    clearButton32Event();
    Serial.println("Button GPIO32 pressed");

    switch (state.robot.currentMode) {
      case MODE_IDLE:
        state.robot.currentMode = MODE_MANUAL_CALIBRATE_WHITE;
        state.buttons.button32PressCount = 1;
        stopRobot("IDLE");
        Serial.println("Mode: manual calibration (white)");
        digitalWrite(kPowerLedPin, HIGH);
        break;

      case MODE_MANUAL_CALIBRATE_WHITE:
        state.buttons.button32PressCount = 2;
        Serial.println("Starting white calibration...");
        calibrateWhiteSensors();
        state.robot.currentMode = MODE_MANUAL_CALIBRATE_BLACK;
        break;

      case MODE_MANUAL_CALIBRATE_BLACK:
        state.buttons.button32PressCount = 3;
        Serial.println("Starting black calibration...");
        calibrateBlackSensors();
        calculateThresholds();
        state.robot.currentMode = MODE_MANUAL_RUNNING;
        break;

      case MODE_MANUAL_RUNNING:
        state.buttons.button32PressCount = 4;
        Serial.println("Starting line following...");
        startRobotRun();
        break;

      default:
        break;
    }

    blinkStatusLed(state.buttons.button32PressCount);
  }

  if (state.buttons.button19StateChanged && state.buttons.button19Pressed) {
    clearButton19Event();
    Serial.println("STOP button pressed");
    stopRobot("STOPPED", true);
    Serial.println("Robot stopped and reset to IDLE mode");
    blinkStatusLed(5);
  }
}

}  // namespace robot
