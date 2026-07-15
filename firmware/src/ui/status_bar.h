#pragma once

#include <lvgl.h>

// Thin bar (WiFi / Hue / companion reachability dots + a reset-network
// button) meant to sit above the dashboard_ui tabview.
namespace status_bar {

lv_obj_t *build(lv_obj_t *parent);

void set_wifi_ok(bool ok);
void set_hue_ok(bool ok);
void set_companion_ok(bool ok);

} // namespace status_bar
