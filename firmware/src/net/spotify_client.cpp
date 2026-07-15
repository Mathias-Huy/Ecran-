#include "spotify_client.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>

#include "config_store.h"

namespace spotify_client {

namespace {

constexpr uint32_t kTimeoutMs = 2000;

String base_url() {
    return String("http://") + config_store::companion_ip() + ":" + config_store::companion_port();
}

const char *path_for(Action action) {
    switch (action) {
        case Action::Play:     return "/spotify/play";
        case Action::Pause:    return "/spotify/pause";
        case Action::Next:     return "/spotify/next";
        case Action::Previous: return "/spotify/previous";
    }
    return "/spotify/play";
}

} // namespace

bool fetch_now_playing(NowPlaying &out) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + "/spotify/now-playing");
    http.addHeader("Authorization", String("Bearer ") + config_store::companion_token());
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

    out.is_playing = doc["is_playing"] | false;
    out.track = doc["track"].isNull() ? "" : doc["track"].as<String>();
    out.artist = doc["artist"].isNull() ? "" : doc["artist"].as<String>();
    return true;
}

bool send(Action action) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    http.begin(base_url() + path_for(action));
    http.addHeader("Authorization", String("Bearer ") + config_store::companion_token());
    int status = http.POST("");
    http.end();
    return status >= 200 && status < 300;
}

} // namespace spotify_client
