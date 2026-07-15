#pragma once

#include <Arduino.h>
#include <vector>

namespace hue_client {

struct Light {
    String id;      // Hue resource id, e.g. "1"
    String name;    // friendly name, e.g. "Salon"
    bool on = false;
    uint8_t brightness = 0; // 0-254 (Hue scale)
};

// Fetches the current list of lights + state from the bridge.
// Returns false on network/parse error (list left unmodified).
bool fetch_lights(std::vector<Light> &out);

// Fire-and-forget state change; returns false if the request failed.
bool set_power(const String &light_id, bool on);
bool set_brightness(const String &light_id, uint8_t brightness);

} // namespace hue_client
