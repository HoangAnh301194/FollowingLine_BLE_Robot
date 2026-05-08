#pragma once

namespace robot {

void initializeMotorController();
void driveMotor1(int speed);
void driveMotor2(int speed);
void setMotorSpeeds(int leftSpeed, int rightSpeed);
void stopAllMotors();

}  // namespace robot
