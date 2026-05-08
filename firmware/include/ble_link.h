#pragma once

#include <Arduino.h>

namespace robot {
namespace ble {

void initialize();
void updateStatus();
void sendResponse(const char* status, const char* message);
void sendResponse(const char* status, const String& message);
void sendRobotStatus();
void sendSensorData();
void sendCalibrationProgress(const char* stage, int progress);

}  // namespace ble
}  // namespace robot
