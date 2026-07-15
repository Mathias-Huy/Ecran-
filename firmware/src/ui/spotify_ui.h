#pragma once

#include <lvgl.h>

#include "net/spotify_client.h"

namespace spotify_ui {

void build(lv_obj_t *parent);

// Updates the track/artist labels and play/pause icon. Caller must hold
// the LVGL lock (lvgl_port_lock) - meant to be called from the periodic
// background poller in main.cpp.
void apply(const spotify_client::NowPlaying &now_playing);

} // namespace spotify_ui
