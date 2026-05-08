#pragma once

namespace robot {

void readAllSensors();
void calibrateWhiteSensors();
void calibrateBlackSensors();
void calculateThresholds();
void digitizeSensors();
int calculateLinePosition();
void printSensorValues();
void printCalibrationData();

}  // namespace robot
