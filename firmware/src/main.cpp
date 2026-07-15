#include <Arduino.h>
#include <ESP_Panel_Library.h>
#include <lvgl.h>

// Provided by Espressif's own board-support example, copied in as-is.
// See SETUP.md step 1 - do not hand-edit, it must match the installed
// ESP32_Display_Panel version.
#include "lvgl_port_v8.h"

#include "net/health_checks.h"
#include "net/spotify_client.h"
#include "net/wifi_manager.h"
#include "ui/dashboard_ui.h"
#include "ui/spotify_ui.h"
#include "ui/status_bar.h"

namespace {

ESP_Panel *panel = nullptr;

// Polls WiFi/Hue/companion reachability every 5s and updates the status
// bar dots. Runs on its own task since the HTTP probes block, and must
// never block the LVGL thread.
void status_monitor_task(void *) {
    for (;;) {
        bool wifi_ok = wifi_manager::is_connected();
        bool hue_ok = wifi_ok && health_checks::hue_reachable();
        bool companion_ok = wifi_ok && health_checks::companion_reachable();

        spotify_client::NowPlaying now_playing;
        bool has_now_playing = companion_ok && spotify_client::fetch_now_playing(now_playing);

        lvgl_port_lock(-1);
        status_bar::set_wifi_ok(wifi_ok);
        status_bar::set_hue_ok(hue_ok);
        status_bar::set_companion_ok(companion_ok);
        if (has_now_playing) spotify_ui::apply(now_playing);
        lvgl_port_unlock();

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

} // namespace

void setup() {
    Serial.begin(115200);

    panel = new ESP_Panel();
    panel->init();
    panel->begin();

    lv_init();
    lvgl_port_init(panel->getLcd(), panel->getTouch());

    wifi_manager::connect();

    lvgl_port_lock(-1);
    lv_obj_t *root = lv_obj_create(lv_scr_act());
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);

    status_bar::build(root);
    dashboard_ui::build(root);
    lvgl_port_unlock();

    xTaskCreate(status_monitor_task, "status_monitor", 4096, nullptr, 1, nullptr);
}

void loop() {
    // lvgl_port_init() starts its own LVGL tick/handler task; nothing to
    // pump here. Keep the Arduino loop alive for background WiFi/OTA use.
    delay(1000);
}
