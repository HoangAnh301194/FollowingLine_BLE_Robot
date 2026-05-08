#include "line_control.h"

#include <Arduino.h>

#include "app_config.h"
#include "app_state.h"
#include "motor_control.h"
#include "sensor_array.h"

namespace {

void runPidControl() {
  if (!robot::state.robot.isCalibrated) {
    robot::stopAllMotors();
    return;
  }

  robot::readAllSensors();
  robot::state.sensors.linePosition = robot::calculateLinePosition();

  const int error = robot::state.sensors.linePosition - robot::kDefaultSetpoint;
  const int proportional = error;

  robot::state.control.integral += error;
  robot::state.control.integral = constrain(robot::state.control.integral, -1000, 1000);

  const int derivative = error - robot::state.control.lastError;
  robot::state.control.lastError = error;

  const float pidOutput =
      (robot::state.settings.kp * proportional) +
      (robot::state.settings.ki * robot::state.control.integral) +
      (robot::state.settings.kd * derivative);

  const int correction = constrain(
      static_cast<int>(pidOutput),
      -robot::state.settings.maxSpeed,
      robot::state.settings.maxSpeed);

  int targetSpeed = robot::state.settings.baseSpeed;
  if (abs(error) <= robot::state.settings.straightThreshold) {
    ++robot::state.control.straightLineCounter;
    if (robot::state.control.straightLineCounter >= robot::state.settings.boostEnableCount) {
      targetSpeed = robot::state.settings.boostSpeed;
    }
  } else {
    robot::state.control.straightLineCounter = 0;
  }

  int currentBaseSpeed = robot::state.control.previousBaseSpeed;
  ++robot::state.control.speedChangeCounter;

  if (robot::state.control.speedChangeCounter >= robot::state.settings.speedChangeDelay) {
    robot::state.control.speedChangeCounter = 0;

    if (targetSpeed > robot::state.control.previousBaseSpeed) {
      currentBaseSpeed = min(
          robot::state.control.previousBaseSpeed + robot::state.settings.speedStep,
          targetSpeed);
    } else if (targetSpeed < robot::state.control.previousBaseSpeed) {
      currentBaseSpeed = max(
          robot::state.control.previousBaseSpeed - robot::state.settings.speedStep,
          targetSpeed);
    }

    robot::state.control.previousBaseSpeed = currentBaseSpeed;
  }

  int leftSpeed = currentBaseSpeed - correction;
  int rightSpeed = currentBaseSpeed + correction;

  leftSpeed = constrain(leftSpeed, -robot::state.settings.maxSpeed, robot::state.settings.maxSpeed);
  rightSpeed =
      constrain(rightSpeed, -robot::state.settings.maxSpeed, robot::state.settings.maxSpeed);

  robot::setMotorSpeeds(leftSpeed, rightSpeed);

  static unsigned long lastDebugTime = 0;
  if (millis() - lastDebugTime > 1000) {
    Serial.print("Pos: ");
    Serial.print(robot::state.sensors.linePosition);
    Serial.print(" | Error: ");
    Serial.print(error);
    Serial.print(" | PID: ");
    Serial.print(correction);
    Serial.print(" | Motors: L=");
    Serial.print(leftSpeed);
    Serial.print(" R=");
    Serial.println(rightSpeed);
    lastDebugTime = millis();
  }
}

}  // namespace

namespace robot {

void updateLineFollower() {
  if (state.robot.robotRunning && state.robot.isCalibrated) {
    runPidControl();

    static unsigned long lastBlink = 0;
    if (millis() - lastBlink > 300) {
      digitalWrite(kStatusLedPin, !digitalRead(kStatusLedPin));
      lastBlink = millis();
    }
    return;
  }

  stopAllMotors();
  digitalWrite(kStatusLedPin, LOW);
  state.control.straightLineCounter = 0;
}

}  // namespace robot
