#pragma once

namespace robot {
namespace buzzer {

void start(int frequency, unsigned long durationMs);
void stop();
void update();

}  // namespace buzzer
}  // namespace robot
