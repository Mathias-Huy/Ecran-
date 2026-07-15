#pragma once

#include <Arduino.h>

namespace spotify_client {

struct NowPlaying {
    bool is_playing = false;
    String track;
    String artist;
};

// Talks to the PC companion's /spotify/* endpoints (which hold the
// Spotify Web API credentials) - the device never talks to Spotify
// directly, avoiding TLS/cert handling on the ESP32.
bool fetch_now_playing(NowPlaying &out);

enum class Action { Play, Pause, Next, Previous };
bool send(Action action);

} // namespace spotify_client
