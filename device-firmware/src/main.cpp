#include <Arduino.h>

#include "config.h"
#include "network.h"
#include "telemetry.h"

void setup() {
  Serial.begin(115200);
  network::begin();
}

void loop() {
  static unsigned long lastPublish = 0;
  const unsigned long now = millis();

  network::maintain();

  if (network::isMqttConnected() &&
      (lastPublish == 0 || now - lastPublish >= config::publishIntervalMs)) {
    telemetry::publishSample();
    lastPublish = now;
  }
}
