#pragma once

#include <Arduino.h>

namespace robot {

void setupRobot();
void loopRobot();
void startRobotRun();
void stopRobot(const String& status, bool resetToIdle = false);
void resetRobotToBleIdle();
void resetControlState();

}  // namespace robot
