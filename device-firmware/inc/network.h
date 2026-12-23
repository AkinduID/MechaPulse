#pragma once

namespace network {
void begin();
void maintain();
bool isMqttConnected();
bool publish(const char* topic, const char* payload);
}  // namespace network
