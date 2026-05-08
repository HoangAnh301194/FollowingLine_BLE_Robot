#pragma once

#include <Arduino.h>

namespace robot {

static const char kBleDeviceName[] = "LineFollowing_Robot";
static const char kBleServiceUuid[] = "0000ffe0-0000-1000-8000-00805f9b34fb";
static const char kBleCharacteristicUuid[] = "0000ffe1-0000-1000-8000-00805f9b34fb";

constexpr uint8_t kMotor1ForwardPin = 16;
constexpr uint8_t kMotor1BackwardPin = 17;
constexpr uint8_t kMotor2ForwardPin = 15;
constexpr uint8_t kMotor2BackwardPin = 2;

constexpr uint8_t kMotor1ForwardChannel = 0;
constexpr uint8_t kMotor1BackwardChannel = 1;
constexpr uint8_t kMotor2ForwardChannel = 2;
constexpr uint8_t kMotor2BackwardChannel = 3;

constexpr uint32_t kPwmFrequency = 1000;
constexpr uint8_t kPwmResolutionBits = 8;

constexpr uint8_t kButtonGndPin = 32;
constexpr uint8_t kButtonVccPin = 19;
constexpr unsigned long kButtonDebounceMs = 70;

constexpr uint8_t kPowerLedPin = 25;
constexpr uint8_t kStatusLedPin = 33;
constexpr uint8_t kBuzzerPin = 5;

constexpr uint8_t kMuxSignalPin = 26;
constexpr uint8_t kMuxS0Pin = 13;
constexpr uint8_t kMuxS1Pin = 12;
constexpr uint8_t kMuxS2Pin = 14;
constexpr uint8_t kMuxS3Pin = 27;

constexpr size_t kNumSensors = 16;
constexpr int kCalibrationSamples = 150;
constexpr int kMinSensorValue = 0;
constexpr int kMaxSensorValue = 4095;
constexpr int kDefaultSensorThresholdOffset = 200;

constexpr float kDefaultKp = 1.2f;
constexpr float kDefaultKi = 0.02f;
constexpr float kDefaultKd = 4.0f;
constexpr int kDefaultBaseSpeed = 85;
constexpr int kDefaultMaxSpeed = 180;
constexpr int kDefaultTurnSpeed = 220;
constexpr int kDefaultBoostSpeed = 130;
constexpr int kDefaultStraightThreshold = 60;
constexpr int kDefaultBoostEnableCount = 3;
constexpr int kDefaultSpeedStep = 15;
constexpr int kDefaultSpeedChangeDelay = 2;
constexpr int kDefaultSetpoint = static_cast<int>(((kNumSensors - 1) * 100) / 2);

constexpr unsigned long kBleStatusIntervalMs = 5000;
constexpr unsigned long kStatusLedRefreshIntervalMs = 20;
constexpr unsigned long kLoopDelayUs = 50;

}  // namespace robot
