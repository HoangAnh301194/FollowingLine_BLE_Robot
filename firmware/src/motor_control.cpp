#include "motor_control.h"

#include <Arduino.h>

#include "app_config.h"

namespace {

int clampMotorSpeed(int speed) {
  return constrain(speed, -255, 255);
}

}  // namespace

namespace robot {

void initializeMotorController() {
  Serial.println("Initializing BTS7960 motor drivers...");

  ledcSetup(kMotor1ForwardChannel, kPwmFrequency, kPwmResolutionBits);
  ledcSetup(kMotor1BackwardChannel, kPwmFrequency, kPwmResolutionBits);
  ledcAttachPin(kMotor1ForwardPin, kMotor1ForwardChannel);
  ledcAttachPin(kMotor1BackwardPin, kMotor1BackwardChannel);

  ledcSetup(kMotor2ForwardChannel, kPwmFrequency, kPwmResolutionBits);
  ledcSetup(kMotor2BackwardChannel, kPwmFrequency, kPwmResolutionBits);
  ledcAttachPin(kMotor2ForwardPin, kMotor2ForwardChannel);
  ledcAttachPin(kMotor2BackwardPin, kMotor2BackwardChannel);

  stopAllMotors();

  Serial.println("BTS7960 motors initialized");
}

void driveMotor1(int speed) {
  speed = clampMotorSpeed(speed);

  if (speed > 0) {
    ledcWrite(kMotor1ForwardChannel, speed);
    ledcWrite(kMotor1BackwardChannel, 0);
  } else if (speed < 0) {
    ledcWrite(kMotor1ForwardChannel, 0);
    ledcWrite(kMotor1BackwardChannel, -speed);
  } else {
    ledcWrite(kMotor1ForwardChannel, 0);
    ledcWrite(kMotor1BackwardChannel, 0);
  }
}

void driveMotor2(int speed) {
  speed = clampMotorSpeed(speed);

  if (speed > 0) {
    ledcWrite(kMotor2ForwardChannel, speed);
    ledcWrite(kMotor2BackwardChannel, 0);
  } else if (speed < 0) {
    ledcWrite(kMotor2ForwardChannel, 0);
    ledcWrite(kMotor2BackwardChannel, -speed);
  } else {
    ledcWrite(kMotor2ForwardChannel, 0);
    ledcWrite(kMotor2BackwardChannel, 0);
  }
}

void setMotorSpeeds(int leftSpeed, int rightSpeed) {
  driveMotor1(leftSpeed);
  driveMotor2(rightSpeed);
}

void stopAllMotors() {
  driveMotor1(0);
  driveMotor2(0);
}

}  // namespace robot
