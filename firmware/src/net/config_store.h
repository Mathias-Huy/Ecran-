#pragma once

#include <Arduino.h>

// Persists the settings entered through the WiFiManager captive portal
// (Hue bridge + PC companion) in NVS, so nothing is hardcoded at compile
// time. WiFi credentials themselves are persisted separately by the
// WiFi stack / WiFiManager.
namespace config_store {

String hue_bridge_ip();
String hue_api_key();
String companion_ip();
uint16_t companion_port();
String companion_token();

void set_hue_bridge_ip(const String &value);
void set_hue_api_key(const String &value);
void set_companion_ip(const String &value);
void set_companion_port(uint16_t value);
void set_companion_token(const String &value);

// True once every field above has a non-empty value.
bool is_configured();

} // namespace config_store
