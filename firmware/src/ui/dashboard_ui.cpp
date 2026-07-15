#include "dashboard_ui.h"

#include <lvgl.h>
#include <vector>

#include "net/discord_client.h"
#include "net/hue_client.h"
#include "ui/assets/icon_bulb.h"
#include "ui/mixer_ui.h"
#include "ui/spotify_ui.h"

namespace dashboard_ui {

namespace {

std::vector<hue_client::Light> g_lights;
lv_obj_t *g_lights_list = nullptr;
lv_obj_t *g_discord_status = nullptr;

void set_discord_status(const char *text, lv_color_t color) {
    if (!g_discord_status) return;
    lv_label_set_text(g_discord_status, text);
    lv_obj_set_style_text_color(g_discord_status, color, 0);
}

void light_switch_cb(lv_event_t *e) {
    size_t index = reinterpret_cast<size_t>(lv_event_get_user_data(e));
    if (index >= g_lights.size()) return;
    lv_obj_t *sw = lv_event_get_target(e);
    bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);
    g_lights[index].on = on;
    hue_client::set_power(g_lights[index].id, on);

    lv_obj_t *icon = lv_obj_get_child(lv_obj_get_parent(sw), 0);
    lv_obj_set_style_img_opa(icon, on ? LV_OPA_COVER : LV_OPA_30, 0);
}

void brightness_slider_cb(lv_event_t *e) {
    size_t index = reinterpret_cast<size_t>(lv_event_get_user_data(e));
    if (index >= g_lights.size()) return;
    lv_obj_t *slider = lv_event_get_target(e);
    uint8_t value = static_cast<uint8_t>(lv_slider_get_value(slider));
    g_lights[index].brightness = value;
    hue_client::set_brightness(g_lights[index].id, value);
}

void create_light_row(lv_obj_t *parent, size_t index) {
    const hue_client::Light &light = g_lights[index];

    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_PCT(100), 90);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(row, 12, 0);

    lv_obj_t *icon = lv_img_create(row);
    lv_img_set_src(icon, &icon_bulb);
    lv_obj_set_style_img_opa(icon, light.on ? LV_OPA_COVER : LV_OPA_30, 0);

    lv_obj_t *name = lv_label_create(row);
    lv_label_set_text(name, light.name.c_str());
    lv_obj_set_width(name, 160);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_20, 0);

    lv_obj_t *slider = lv_slider_create(row);
    lv_obj_set_width(slider, 320);
    lv_slider_set_range(slider, 0, 254);
    lv_slider_set_value(slider, light.brightness, LV_ANIM_OFF);
    lv_obj_add_event_cb(slider, brightness_slider_cb, LV_EVENT_RELEASED,
                         reinterpret_cast<void *>(index));

    lv_obj_t *sw = lv_switch_create(row);
    lv_obj_add_state(sw, light.on ? LV_STATE_CHECKED : 0);
    lv_obj_add_event_cb(sw, light_switch_cb, LV_EVENT_VALUE_CHANGED,
                         reinterpret_cast<void *>(index));
}

void refresh_lights(lv_obj_t *container) {
    lv_obj_clean(container);
    g_lights.clear();

    if (!hue_client::fetch_lights(g_lights)) {
        lv_obj_t *err = lv_label_create(container);
        lv_label_set_text(err, "Pont Hue injoignable - verifie SETUP.md");
        return;
    }

    for (size_t i = 0; i < g_lights.size(); ++i) {
        create_light_row(container, i);
    }
}

void refresh_btn_cb(lv_event_t *e) {
    refresh_lights(g_lights_list);
}

void build_hue_tab(lv_obj_t *parent) {
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);

    lv_obj_t *header = lv_obj_create(parent);
    lv_obj_remove_style_all(header);
    lv_obj_set_size(header, LV_PCT(100), 40);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "Lumieres Hue");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);

    lv_obj_t *refresh_btn = lv_btn_create(header);
    lv_obj_add_event_cb(refresh_btn, refresh_btn_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *refresh_label = lv_label_create(refresh_btn);
    lv_label_set_text(refresh_label, LV_SYMBOL_REFRESH " Actualiser");

    g_lights_list = lv_obj_create(parent);
    lv_obj_set_size(g_lights_list, LV_PCT(100), LV_PCT(85));
    lv_obj_set_flex_flow(g_lights_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(g_lights_list, 8, 0);

    refresh_lights(g_lights_list);
}

void discord_btn_cb(lv_event_t *e) {
    auto action = static_cast<discord_client::Action>(
        reinterpret_cast<uintptr_t>(lv_event_get_user_data(e)));
    bool ok = discord_client::send(action);
    set_discord_status(ok ? "Envoye" : "Echec - companion PC injoignable",
                        ok ? lv_palette_main(LV_PALETTE_GREEN) : lv_palette_main(LV_PALETTE_RED));
}

lv_obj_t *create_discord_button(lv_obj_t *parent, const char *text, discord_client::Action action) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 220, 100);
    lv_obj_add_event_cb(btn, discord_btn_cb, LV_EVENT_CLICKED,
                         reinterpret_cast<void *>(static_cast<uintptr_t>(action)));

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(label);
    return btn;
}

void build_discord_tab(lv_obj_t *parent) {
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *buttons = lv_obj_create(parent);
    lv_obj_remove_style_all(buttons);
    lv_obj_set_size(buttons, LV_PCT(100), 140);
    lv_obj_set_flex_flow(buttons, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(buttons, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    create_discord_button(buttons, LV_SYMBOL_MUTE "\nMute", discord_client::Action::ToggleMute);
    create_discord_button(buttons, LV_SYMBOL_VOLUME_MID "\nDeafen", discord_client::Action::ToggleDeafen);
    create_discord_button(buttons, LV_SYMBOL_CLOSE "\nDeconnexion", discord_client::Action::Disconnect);

    g_discord_status = lv_label_create(parent);
    lv_label_set_text(g_discord_status, "Pret");
    lv_obj_set_style_text_font(g_discord_status, &lv_font_montserrat_20, 0);
}

} // namespace

void build(lv_obj_t *parent) {
    lv_obj_t *tabview = lv_tabview_create(parent, LV_DIR_TOP, 50);
    lv_obj_set_width(tabview, LV_PCT(100));
    lv_obj_set_flex_grow(tabview, 1);

    lv_obj_t *tab_hue = lv_tabview_add_tab(tabview, "Lumieres");
    lv_obj_t *tab_discord = lv_tabview_add_tab(tabview, "Discord");
    lv_obj_t *tab_spotify = lv_tabview_add_tab(tabview, "Spotify");
    lv_obj_t *tab_mixer = lv_tabview_add_tab(tabview, "Volume");

    build_hue_tab(tab_hue);
    build_discord_tab(tab_discord);
    spotify_ui::build(tab_spotify);
    mixer_ui::build(tab_mixer);
}

} // namespace dashboard_ui
