#include "sensor_array.h"

#include <Arduino.h>
#include <ArduinoJson.h>

#include "app_config.h"
#include "app_state.h"
#include "ble_link.h"
#include "buzzer.h"

namespace {

int readMuxChannel(int channel) {
  if (channel < 0 || channel >= static_cast<int>(robot::kNumSensors)) {
    return 0;
  }

  digitalWrite(robot::kMuxS0Pin, (channel & 0x01) ? HIGH : LOW);
  digitalWrite(robot::kMuxS1Pin, (channel & 0x02) ? HIGH : LOW);
  digitalWrite(robot::kMuxS2Pin, (channel & 0x04) ? HIGH : LOW);
  digitalWrite(robot::kMuxS3Pin, (channel & 0x08) ? HIGH : LOW);

  delayMicroseconds(2);
  return analogRead(robot::kMuxSignalPin);
}

void resetSensorBuffer(int* values) {
  for (size_t i = 0; i < robot::kNumSensors; ++i) {
    values[i] = 0;
  }
}

void averageSensorBuffer(int* values) {
  for (size_t i = 0; i < robot::kNumSensors; ++i) {
    values[i] /= robot::kCalibrationSamples;
  }
}

void runCountdown(int frequency) {
  for (int countdown = 3; countdown > 0; --countdown) {
    Serial.println("Starting in: " + String(countdown));
    digitalWrite(robot::kStatusLedPin, HIGH);
    robot::buzzer::start(frequency, 150);
    delay(200);
    digitalWrite(robot::kStatusLedPin, LOW);
    delay(800);
  }
}

void runCalibrationStage(
    const char* header,
    const char* prompt,
    const char* stage,
    int* targetValues,
    int countdownFrequency,
    int completionFrequency,
    unsigned long completionDurationMs,
    const char* startMessage,
    const char* successMessage) {
  Serial.println(header);
  Serial.println(prompt);

  if (robot::state.robot.bleClientConnected) {
    robot::ble::sendResponse("INFO", startMessage);
  }

  runCountdown(countdownFrequency);
  resetSensorBuffer(targetValues);

  Serial.println(String("Sampling stage: ") + stage);
  for (int sample = 0; sample < robot::kCalibrationSamples; ++sample) {
    robot::readAllSensors();

    for (size_t i = 0; i < robot::kNumSensors; ++i) {
      targetValues[i] += robot::state.sensors.raw[i];
    }

    digitalWrite(robot::kStatusLedPin, (sample % 10) < 5 ? HIGH : LOW);
    delay(20);

    if (sample % 30 == 0) {
      const int progress = (sample * 100) / robot::kCalibrationSamples;
      Serial.println("Progress: " + String(progress) + "%");

      if (robot::state.robot.bleClientConnected) {
        robot::ble::sendCalibrationProgress(stage, progress);
      }
    }
  }

  averageSensorBuffer(targetValues);
  digitalWrite(robot::kStatusLedPin, LOW);
  robot::buzzer::start(completionFrequency, completionDurationMs);
  Serial.println(successMessage);
}

}  // namespace

namespace robot {

void readAllSensors() {
  for (size_t i = 0; i < kNumSensors; ++i) {
    state.sensors.raw[i] = readMuxChannel(static_cast<int>(i));
    delayMicroseconds(4);
  }
}

void calibrateWhiteSensors() {
  runCalibrationStage(
      "=== CALIBRATION WHITE SURFACE ===",
      "Place the robot on the white surface.",
      "white",
      state.sensors.white,
      1500,
      2000,
      300,
      "Starting white calibration in 3 seconds...",
      "White calibration completed.");
}

void calibrateBlackSensors() {
  runCalibrationStage(
      "=== CALIBRATION BLACK LINE ===",
      "Place the robot over the black line.",
      "black",
      state.sensors.black,
      1800,
      2500,
      500,
      "Starting black calibration in 3 seconds...",
      "Black calibration completed.");
}

void calculateThresholds() {
  Serial.println("Calculating thresholds...");

  for (size_t i = 0; i < kNumSensors; ++i) {
    state.sensors.thresholds[i] =
        ((state.sensors.white[i] + state.sensors.black[i]) / 2) +
        state.settings.sensorThresholdOffset;

    if (state.sensors.thresholds[i] > kMaxSensorValue) {
      state.sensors.thresholds[i] = kMaxSensorValue - 100;
    }

    if (state.sensors.thresholds[i] < kMinSensorValue + 100) {
      state.sensors.thresholds[i] = kMinSensorValue + 100;
    }
  }

  state.robot.isCalibrated = true;

  robot::buzzer::start(3000, 200);
  delay(300);
  robot::buzzer::start(2000, 200);

  Serial.println("Threshold calculation completed.");
  printCalibrationData();
}

void digitizeSensors() {
  state.sensors.lineDetected = false;

  for (size_t i = 0; i < kNumSensors; ++i) {
    state.sensors.digital[i] = (state.sensors.raw[i] < state.sensors.thresholds[i]);
    if (state.sensors.digital[i]) {
      state.sensors.lineDetected = true;
    }
  }
}

int calculateLinePosition() {
  if (!state.robot.isCalibrated) {
    return kDefaultSetpoint;
  }

  digitizeSensors();
  if (!state.sensors.lineDetected) {
    return state.sensors.lastValidPosition;
  }

  long weightedSum = 0;
  long activeSensors = 0;

  for (size_t i = 0; i < kNumSensors; ++i) {
    if (state.sensors.digital[i]) {
      weightedSum += static_cast<long>(i) * 100L;
      ++activeSensors;
    }
  }

  if (activeSensors > 0) {
    const int position = static_cast<int>(weightedSum / activeSensors);
    state.sensors.lastValidPosition = position;
    return position;
  }

  return state.sensors.lastValidPosition;
}

void printSensorValues() {
  Serial.print("Raw: ");
  for (size_t i = 0; i < kNumSensors; ++i) {
    Serial.print(state.sensors.raw[i]);
    Serial.print('\t');
  }

  Serial.print(" | Digital: ");
  for (size_t i = 0; i < kNumSensors; ++i) {
    Serial.print(state.sensors.digital[i] ? '1' : '0');
  }

  Serial.print(" | Pos: ");
  Serial.println(state.sensors.linePosition);
}

void printCalibrationData() {
  Serial.println();
  Serial.println("Calibration data:");
  Serial.println("Sensor\tWhite\tBlack\tThreshold");

  for (size_t i = 0; i < kNumSensors; ++i) {
    Serial.print(i);
    Serial.print('\t');
    Serial.print(state.sensors.white[i]);
    Serial.print('\t');
    Serial.print(state.sensors.black[i]);
    Serial.print('\t');
    Serial.println(state.sensors.thresholds[i]);
  }

  Serial.println();
}

}  // namespace robot
