#include "health_checks.h"

#include <HTTPClient.h>

#include "config_store.h"

namespace health_checks {

namespace {
constexpr uint32_t kTimeoutMs = 1500;
} // namespace

bool hue_reachable() {
    if (config_store::hue_bridge_ip().isEmpty()) return false;
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(String("http://") + config_store::hue_bridge_ip() + "/api/" +
               config_store::hue_api_key() + "/config");
    int status = http.GET();
    http.end();
    return status == HTTP_CODE_OK;
}

bool companion_reachable() {
    if (config_store::companion_ip().isEmpty()) return false;
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(String("http://") + config_store::companion_ip() + ":" +
               config_store::companion_port() + "/health");
    int status = http.GET();
    http.end();
    return status == HTTP_CODE_OK;
}

} // namespace health_checks
