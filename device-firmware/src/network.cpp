#include "network.h"

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFi.h>

#include "config.h"

namespace {
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
unsigned long lastWifiAttempt = 0;
unsigned long lastMqttAttempt = 0;
bool wifiWasConnected = false;
constexpr unsigned long reconnectIntervalMs = 5000;
}  // namespace

namespace network {
void begin() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(config::wifiSsid, config::wifiPassword);
  mqttClient.setServer(config::mqttServer, config::mqttPort);
  mqttClient.setBufferSize(512);
  lastWifiAttempt = millis();
  Serial.println("Connecting to WiFi");
}

void maintain() {
  const unsigned long now = millis();

  if (WiFi.status() != WL_CONNECTED) {
    wifiWasConnected = false;
    if (mqttClient.connected()) {
      mqttClient.disconnect();
    }

    if (now - lastWifiAttempt >= reconnectIntervalMs) {
      lastWifiAttempt = now;
      WiFi.begin(config::wifiSsid, config::wifiPassword);
      Serial.println("Retrying WiFi connection");
    }
    return;
  }

  if (!wifiWasConnected) {
    wifiWasConnected = true;
    Serial.println("Connected to WiFi");
  }

  if (!mqttClient.connected()) {
    if (now - lastMqttAttempt >= reconnectIntervalMs) {
      lastMqttAttempt = now;
      Serial.println("Connecting to MQTT");
      if (mqttClient.connect(
              config::mqttClientId, config::mqttUser, config::mqttPassword)) {
        Serial.println("Connected to MQTT");
      } else {
        Serial.print("MQTT connection failed with state ");
        Serial.println(mqttClient.state());
      }
    }
    return;
  }

  mqttClient.loop();
}

bool isMqttConnected() {
  return mqttClient.connected();
}

bool publish(const char* topic, const char* payload) {
  return mqttClient.publish(topic, payload);
}
}  // namespace network
