#include "telemetry.h"

#include <Arduino.h>
#include <ArduinoJson.h>

#include "config.h"
#include "network.h"

namespace telemetry {
bool publishSample() {
  StaticJsonDocument<192> document;
  document["device"] = "ESP32";
  document["sensorType"] = "Temperature";
  JsonArray values = document.createNestedArray("values");
  values.add(20);
  values.add(21);
  values.add(23);

  char payload[128];
  const size_t payloadLength = serializeJson(document, payload, sizeof(payload));
  if (payloadLength == 0 || payloadLength >= sizeof(payload)) {
    Serial.println("Failed to serialize telemetry");
    return false;
  }

  Serial.println("Sending telemetry to MQTT");
  Serial.println(payload);
  if (network::publish(config::telemetryTopic, payload)) {
    Serial.println("Telemetry sent");
    return true;
  }

  Serial.println("Failed to send telemetry");
  return false;
}
}  // namespace telemetry
