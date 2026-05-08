#include "buzzer.h"

#include <Arduino.h>

#include "app_config.h"
#include "app_state.h"

namespace robot {
namespace buzzer {

void start(int frequency, unsigned long durationMs) {
  if (frequency <= 0 || durationMs == 0) {
    stop();
    return;
  }

  state.buzzer.halfPeriod = 1000UL / (static_cast<unsigned long>(frequency) * 2UL);
  if (state.buzzer.halfPeriod == 0) {
    state.buzzer.halfPeriod = 1;
  }

  state.buzzer.startTime = millis();
  state.buzzer.duration = durationMs;
  state.buzzer.lastToggle = millis();
  state.buzzer.active = true;
  state.buzzer.state = false;

  digitalWrite(kBuzzerPin, LOW);
}

void stop() {
  state.buzzer.active = false;
  state.buzzer.state = false;
  digitalWrite(kBuzzerPin, LOW);
}

void update() {
  if (!state.buzzer.active) {
    return;
  }

  const unsigned long now = millis();
  if (now - state.buzzer.startTime >= state.buzzer.duration) {
    stop();
    return;
  }

  if (now - state.buzzer.lastToggle >= state.buzzer.halfPeriod) {
    state.buzzer.lastToggle = now;
    state.buzzer.state = !state.buzzer.state;
    digitalWrite(kBuzzerPin, state.buzzer.state ? HIGH : LOW);
  }
}

}  // namespace buzzer
}  // namespace robot
