#include "hardware_io.h"

#include <Arduino.h>

#include "app_config.h"

namespace robot {

void initializePins() {
  pinMode(kButtonGndPin, INPUT_PULLUP);
  pinMode(kButtonVccPin, INPUT_PULLDOWN);

  pinMode(kStatusLedPin, OUTPUT);
  pinMode(kPowerLedPin, OUTPUT);
  pinMode(kBuzzerPin, OUTPUT);

  pinMode(kMuxS0Pin, OUTPUT);
  pinMode(kMuxS1Pin, OUTPUT);
  pinMode(kMuxS2Pin, OUTPUT);
  pinMode(kMuxS3Pin, OUTPUT);
  pinMode(kMuxSignalPin, INPUT);

  digitalWrite(kStatusLedPin, LOW);
  digitalWrite(kPowerLedPin, LOW);
  digitalWrite(kBuzzerPin, LOW);

  Serial.println("Pins initialized");
}

void initializeSensorMux() {
  digitalWrite(kMuxS0Pin, LOW);
  digitalWrite(kMuxS1Pin, LOW);
  digitalWrite(kMuxS2Pin, LOW);
  digitalWrite(kMuxS3Pin, LOW);

  Serial.println("MUX74HC4067 initialized");
}

}  // namespace robot
