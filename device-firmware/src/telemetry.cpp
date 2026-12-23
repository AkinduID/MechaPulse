#include "telemetry.h"

#include <Arduino.h>
#include <ArduinoJson.h>

#include "config.h"
#include "network.h"

namespace telemetry {
bool publishSample(const audio::Features& features) {
  StaticJsonDocument<384> document;
  document["device"] = "ESP32";
  document["sensorType"] = "MAX9814";
  document["sampleRate"] = audio::sampleRateHz;
  document["sampleCount"] = audio::sampleCount;
  JsonObject featureValues = document.createNestedObject("features");
  featureValues["RMS"] = features.rms;
  featureValues["Mean"] = features.mean;
  featureValues["MA1"] = features.ma1;
  featureValues["MA2"] = features.ma2;
  featureValues["MA3"] = features.ma3;
  featureValues["F1"] = features.f1;
  featureValues["F2"] = features.f2;
  featureValues["F3"] = features.f3;

  char payload[384];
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
