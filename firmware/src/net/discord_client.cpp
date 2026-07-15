#include "discord_client.h"

#include <HTTPClient.h>

#include "config_store.h"

namespace discord_client {

namespace {

constexpr uint32_t kTimeoutMs = 2000;

const char *path_for(Action action) {
    switch (action) {
        case Action::ToggleMute:   return "/discord/mute";
        case Action::ToggleDeafen: return "/discord/deafen";
        case Action::Disconnect:   return "/discord/disconnect";
    }
    return "/discord/mute";
}

} // namespace

bool send(Action action) {
    HTTPClient http;
    http.setTimeout(kTimeoutMs);
    String url = String("http://") + config_store::companion_ip() + ":" +
                 config_store::companion_port() + path_for(action);
    http.begin(url);
    http.addHeader("Authorization", String("Bearer ") + config_store::companion_token());
    // Companion decides the actual keypress; body is empty.
    int status = http.POST("");
    http.end();
    return status >= 200 && status < 300;
}

} // namespace discord_client
