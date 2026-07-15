#pragma once

#include <Arduino.h>
#include <vector>

namespace mixer_client {

struct Session {
    int pid = 0;
    String name;
    uint8_t volume = 0; // 0-100
    bool muted = false;
};

bool fetch_sessions(std::vector<Session> &out);
bool set_volume(int pid, uint8_t volume);
bool set_mute(int pid, bool muted);

struct AudioOutput {
    int index = 0;
    String name;
    bool is_default = false;
};

bool fetch_outputs(std::vector<AudioOutput> &out);
bool select_output(int index);

} // namespace mixer_client
