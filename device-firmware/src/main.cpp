#include <Arduino.h>

#include "audio.h"
#include "config.h"
#include "network.h"
#include "telemetry.h"

void setup() {
  Serial.begin(115200);
  audio::begin();
  network::begin();
}

void loop() {
  static unsigned long lastPublish = 0;
  const unsigned long now = millis();

  network::maintain();

  if (network::isMqttConnected() &&
      (lastPublish == 0 || now - lastPublish >= config::publishIntervalMs)) {
    audio::Features features{};
    audio::captureFeatures(features);
    telemetry::publishSample(features);
    lastPublish = now;
  }
}
