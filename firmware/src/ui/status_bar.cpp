#include "status_bar.h"

#include "net/wifi_manager.h"

namespace status_bar {

namespace {

lv_obj_t *g_wifi_dot = nullptr;
lv_obj_t *g_hue_dot = nullptr;
lv_obj_t *g_companion_dot = nullptr;

lv_obj_t *create_dot(lv_obj_t *parent) {
    lv_obj_t *dot = lv_obj_create(parent);
    lv_obj_remove_style_all(dot);
    lv_obj_set_size(dot, 10, 10);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_palette_main(LV_PALETTE_GREY), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    return dot;
}

lv_obj_t *create_indicator(lv_obj_t *parent, const char *label_text, lv_obj_t **dot_out) {
    lv_obj_t *group = lv_obj_create(parent);
    lv_obj_remove_style_all(group);
    lv_obj_set_flex_flow(group, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(group, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(group, 6, 0);
    lv_obj_set_size(group, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    *dot_out = create_dot(group);

    lv_obj_t *label = lv_label_create(group);
    lv_label_set_text(label, label_text);
    return group;
}

void set_dot(lv_obj_t *dot, bool ok) {
    if (!dot) return;
    lv_obj_set_style_bg_color(dot, ok ? lv_palette_main(LV_PALETTE_GREEN) : lv_palette_main(LV_PALETTE_RED), 0);
}

void reset_btn_cb(lv_event_t *e) {
    wifi_manager::reset_and_restart();
}

} // namespace

lv_obj_t *build(lv_obj_t *parent) {
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_set_size(bar, LV_PCT(100), 32);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(bar, 14, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x1a1d24), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);

    lv_obj_t *indicators = lv_obj_create(bar);
    lv_obj_remove_style_all(indicators);
    lv_obj_set_flex_flow(indicators, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(indicators, 16, 0);
    lv_obj_set_size(indicators, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    create_indicator(indicators, "WiFi", &g_wifi_dot);
    create_indicator(indicators, "Hue", &g_hue_dot);
    create_indicator(indicators, "PC", &g_companion_dot);

    lv_obj_t *reset_btn = lv_btn_create(bar);
    lv_obj_set_style_pad_all(reset_btn, 4, 0);
    lv_obj_add_event_cb(reset_btn, reset_btn_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *reset_label = lv_label_create(reset_btn);
    lv_label_set_text(reset_label, LV_SYMBOL_SETTINGS);

    return bar;
}

void set_wifi_ok(bool ok) { set_dot(g_wifi_dot, ok); }
void set_hue_ok(bool ok) { set_dot(g_hue_dot, ok); }
void set_companion_ok(bool ok) { set_dot(g_companion_dot, ok); }

} // namespace status_bar
