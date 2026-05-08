#include "status_led.h"

#include <Arduino.h>

#include "app_config.h"
#include "app_state.h"

namespace {

void updateBlePulse() {
  static unsigned long lastBleBlink = 0;
  static bool pulseUp = true;
  static int intensity = 0;

  if (millis() - lastBleBlink <= 20) {
    return;
  }

  if (pulseUp) {
    intensity += 5;
    if (intensity >= 255) {
      intensity = 255;
      pulseUp = false;
    }
  } else {
    intensity -= 5;
    if (intensity <= 0) {
      intensity = 0;
      pulseUp = true;
    }
  }

  analogWrite(robot::kPowerLedPin, intensity);
  lastBleBlink = millis();
}

void updateCalibrationBlink() {
  static unsigned long lastCalibrationBlink = 0;
  if (millis() - lastCalibrationBlink > 500) {
    digitalWrite(robot::kPowerLedPin, !digitalRead(robot::kPowerLedPin));
    lastCalibrationBlink = millis();
  }
}

void updateRunningBlink() {
  static unsigned long lastRunningBlink = 0;
  if (millis() - lastRunningBlink > 150) {
    digitalWrite(robot::kPowerLedPin, !digitalRead(robot::kPowerLedPin));
    lastRunningBlink = millis();
  }
}

}  // namespace

namespace robot {

void updateModeLed() {
  switch (state.robot.currentMode) {
    case MODE_IDLE:
      digitalWrite(kPowerLedPin, LOW);
      break;

    case MODE_BLE:
      updateBlePulse();
      break;

    case MODE_MANUAL_CALIBRATE_WHITE:
    case MODE_MANUAL_CALIBRATE_BLACK:
      updateCalibrationBlink();
      break;

    case MODE_MANUAL_RUNNING:
      if (state.robot.robotRunning) {
        updateRunningBlink();
      } else {
        digitalWrite(kPowerLedPin, HIGH);
      }
      break;

    default:
      break;
  }
}

}  // namespace robot
