#pragma once

#if __has_include("secrets.h")
#include "secrets.h"
#endif

#ifndef MECHAPULSE_WIFI_SSID
#define MECHAPULSE_WIFI_SSID ""
#endif

#ifndef MECHAPULSE_WIFI_PASSWORD
#define MECHAPULSE_WIFI_PASSWORD ""
#endif

#ifndef MECHAPULSE_MQTT_SERVER
#define MECHAPULSE_MQTT_SERVER ""
#endif

#ifndef MECHAPULSE_MQTT_PORT
#define MECHAPULSE_MQTT_PORT 1883
#endif

#ifndef MECHAPULSE_MQTT_USER
#define MECHAPULSE_MQTT_USER ""
#endif

#ifndef MECHAPULSE_MQTT_PASSWORD
#define MECHAPULSE_MQTT_PASSWORD ""
#endif

namespace config {
constexpr char wifiSsid[] = MECHAPULSE_WIFI_SSID;
constexpr char wifiPassword[] = MECHAPULSE_WIFI_PASSWORD;
constexpr char mqttServer[] = MECHAPULSE_MQTT_SERVER;
constexpr int mqttPort = MECHAPULSE_MQTT_PORT;
constexpr char mqttUser[] = MECHAPULSE_MQTT_USER;
constexpr char mqttPassword[] = MECHAPULSE_MQTT_PASSWORD;
constexpr char mqttClientId[] = "MechaPulse-ESP32";
constexpr char telemetryTopic[] = "esp/test";
constexpr int microphonePin = 34;
constexpr unsigned long publishIntervalMs = 1000;
}  // namespace config
