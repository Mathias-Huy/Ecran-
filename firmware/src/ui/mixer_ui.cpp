#include "mixer_ui.h"

#include <vector>

#include "net/mixer_client.h"

namespace mixer_ui {

namespace {

std::vector<mixer_client::Session> g_sessions;
std::vector<mixer_client::AudioOutput> g_outputs;
lv_obj_t *g_list = nullptr;
lv_obj_t *g_output_dropdown = nullptr;

void volume_slider_cb(lv_event_t *e) {
    size_t index = reinterpret_cast<size_t>(lv_event_get_user_data(e));
    if (index >= g_sessions.size()) return;
    lv_obj_t *slider = lv_event_get_target(e);
    uint8_t value = static_cast<uint8_t>(lv_slider_get_value(slider));
    g_sessions[index].volume = value;
    mixer_client::set_volume(g_sessions[index].pid, value);
}

void mute_btn_cb(lv_event_t *e) {
    size_t index = reinterpret_cast<size_t>(lv_event_get_user_data(e));
    if (index >= g_sessions.size()) return;
    g_sessions[index].muted = !g_sessions[index].muted;
    mixer_client::set_mute(g_sessions[index].pid, g_sessions[index].muted);

    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *label = lv_obj_get_child(btn, 0);
    lv_label_set_text(label, g_sessions[index].muted ? LV_SYMBOL_MUTE : LV_SYMBOL_VOLUME_MID);
}

void create_session_row(lv_obj_t *parent, size_t index) {
    const mixer_client::Session &session = g_sessions[index];

    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_set_size(row, LV_PCT(100), 90);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(row, 12, 0);

    lv_obj_t *name = lv_label_create(row);
    lv_label_set_text(name, session.name.c_str());
    lv_obj_set_width(name, 180);
    lv_obj_set_style_text_font(name, &lv_font_montserrat_20, 0);

    lv_obj_t *slider = lv_slider_create(row);
    lv_obj_set_width(slider, 320);
    lv_slider_set_range(slider, 0, 100);
    lv_slider_set_value(slider, session.volume, LV_ANIM_OFF);
    lv_obj_add_event_cb(slider, volume_slider_cb, LV_EVENT_RELEASED,
                         reinterpret_cast<void *>(index));

    lv_obj_t *mute_btn = lv_btn_create(row);
    lv_obj_set_size(mute_btn, 50, 50);
    lv_obj_add_event_cb(mute_btn, mute_btn_cb, LV_EVENT_CLICKED,
                         reinterpret_cast<void *>(index));
    lv_obj_t *mute_label = lv_label_create(mute_btn);
    lv_label_set_text(mute_label, session.muted ? LV_SYMBOL_MUTE : LV_SYMBOL_VOLUME_MID);
    lv_obj_center(mute_label);
}

void refresh_sessions(lv_obj_t *container) {
    lv_obj_clean(container);
    g_sessions.clear();

    if (!mixer_client::fetch_sessions(g_sessions)) {
        lv_obj_t *err = lv_label_create(container);
        lv_label_set_text(err, "Companion PC injoignable - verifie SETUP.md");
        return;
    }

    if (g_sessions.empty()) {
        lv_obj_t *empty = lv_label_create(container);
        lv_label_set_text(empty, "Aucune application avec du son actif");
        return;
    }

    for (size_t i = 0; i < g_sessions.size(); ++i) {
        create_session_row(container, i);
    }
}

void output_dropdown_cb(lv_event_t *e) {
    lv_obj_t *dd = lv_event_get_target(e);
    uint16_t selected = lv_dropdown_get_selected(dd);
    if (selected >= g_outputs.size()) return;
    mixer_client::select_output(g_outputs[selected].index);
}

void refresh_outputs() {
    if (!g_output_dropdown) return;
    g_outputs.clear();

    if (!mixer_client::fetch_outputs(g_outputs) || g_outputs.empty()) {
        lv_dropdown_set_options(g_output_dropdown, "Sortie audio indisponible");
        return;
    }

    String options;
    uint16_t default_index = 0;
    for (size_t i = 0; i < g_outputs.size(); ++i) {
        if (i > 0) options += "\n";
        options += g_outputs[i].name;
        if (g_outputs[i].is_default) default_index = static_cast<uint16_t>(i);
    }
    lv_dropdown_set_options(g_output_dropdown, options.c_str());
    lv_dropdown_set_selected(g_output_dropdown, default_index);
}

void refresh_btn_cb(lv_event_t *e) {
    refresh_sessions(g_list);
    refresh_outputs();
}

} // namespace

void build(lv_obj_t *parent) {
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);

    lv_obj_t *header = lv_obj_create(parent);
    lv_obj_remove_style_all(header);
    lv_obj_set_size(header, LV_PCT(100), 40);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *title = lv_label_create(header);
    lv_label_set_text(title, "Melangeur de volume");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);

    lv_obj_t *refresh_btn = lv_btn_create(header);
    lv_obj_add_event_cb(refresh_btn, refresh_btn_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *refresh_label = lv_label_create(refresh_btn);
    lv_label_set_text(refresh_label, LV_SYMBOL_REFRESH " Actualiser");

    lv_obj_t *output_row = lv_obj_create(parent);
    lv_obj_remove_style_all(output_row);
    lv_obj_set_size(output_row, LV_PCT(100), 44);
    lv_obj_set_flex_flow(output_row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(output_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(output_row, 10, 0);

    lv_obj_t *output_label = lv_label_create(output_row);
    lv_label_set_text(output_label, "Sortie audio:");

    g_output_dropdown = lv_dropdown_create(output_row);
    lv_obj_set_width(g_output_dropdown, 380);
    lv_obj_add_event_cb(g_output_dropdown, output_dropdown_cb, LV_EVENT_VALUE_CHANGED, nullptr);
    refresh_outputs();

    g_list = lv_obj_create(parent);
    lv_obj_set_size(g_list, LV_PCT(100), LV_PCT(85));
    lv_obj_set_flex_flow(g_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(g_list, 8, 0);

    refresh_sessions(g_list);
}

} // namespace mixer_ui
