#include "hue_client.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>

#include "config_store.h"

namespace hue_client {

namespace {

constexpr uint32_t kTimeoutMs = 2000;

String base_url() {
    return String("http://") + config_store::hue_bridge_ip() + "/api/" + config_store::hue_api_key();
}

} // namespace

bool fetch_lights(std::vector<Light> &out) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/lights");
    int status = http.GET();
    if (status != HTTP_CODE_OK) {
        http.end();
        return false;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, http.getStream());
    http.end();
    if (err) {
        return false;
    }

    std::vector<Light> lights;
    for (JsonPairConst kv : doc.as<JsonObjectConst>()) {
        Light light;
        light.id = kv.key().c_str();
        light.name = kv.value()["name"] | light.id;
        light.on = kv.value()["state"]["on"] | false;
        light.brightness = kv.value()["state"]["bri"] | 0;
        lights.push_back(light);
    }

    out = std::move(lights);
    return true;
}

bool set_power(const String &light_id, bool on) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/lights/" + light_id + "/state");
    http.addHeader("Content-Type", "application/json");
    String body = String("{\"on\":") + (on ? "true" : "false") + "}";
    int status = http.PUT(body);
    http.end();
    return status == HTTP_CODE_OK;
}

bool set_brightness(const String &light_id, uint8_t brightness) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/lights/" + light_id + "/state");
    http.addHeader("Content-Type", "application/json");
    String body = String("{\"bri\":") + brightness + "}";
    int status = http.PUT(body);
    http.end();
    return status == HTTP_CODE_OK;
}

} // namespace hue_client
