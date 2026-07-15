#include "mixer_client.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>

#include "config_store.h"

namespace mixer_client {

namespace {

constexpr uint32_t kTimeoutMs = 2000;

String base_url() {
    return String("http://") + config_store::companion_ip() + ":" + config_store::companion_port();
}

void add_auth(HTTPClient &http) {
    http.addHeader("Authorization", String("Bearer ") + config_store::companion_token());
}

} // namespace

bool fetch_sessions(std::vector<Session> &out) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/mixer/sessions");
    add_auth(http);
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

    std::vector<Session> sessions;
    for (JsonObjectConst item : doc["sessions"].as<JsonArrayConst>()) {
        Session s;
        s.pid = item["pid"] | 0;
        s.name = item["name"] | "?";
        s.volume = item["volume"] | 0;
        s.muted = item["muted"] | false;
        sessions.push_back(s);
    }

    out = std::move(sessions);
    return true;
}

bool set_volume(int pid, uint8_t volume) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/mixer/session/" + pid + "/volume");
    add_auth(http);
    http.addHeader("Content-Type", "application/json");
    String body = String("{\"value\":") + volume + "}";
    int status = http.POST(body);
    http.end();
    return status == HTTP_CODE_OK;
}

bool set_mute(int pid, bool muted) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/mixer/session/" + pid + "/mute");
    add_auth(http);
    http.addHeader("Content-Type", "application/json");
    String body = String("{\"muted\":") + (muted ? "true" : "false") + "}";
    int status = http.POST(body);
    http.end();
    return status == HTTP_CODE_OK;
}

bool fetch_outputs(std::vector<AudioOutput> &out) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/audio/outputs");
    add_auth(http);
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

    std::vector<AudioOutput> outputs;
    for (JsonObjectConst item : doc["outputs"].as<JsonArrayConst>()) {
        AudioOutput o;
        o.index = item["index"] | 0;
        o.name = item["name"] | "?";
        o.is_default = item["is_default"] | false;
        outputs.push_back(o);
    }

    out = std::move(outputs);
    return true;
}

bool select_output(int index) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/audio/outputs/" + index + "/select");
    add_auth(http);
    int status = http.POST("");
    http.end();
    return status == HTTP_CODE_OK;
}

} // namespace mixer_client
