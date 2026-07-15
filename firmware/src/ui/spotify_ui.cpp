#include "spotify_ui.h"

namespace spotify_ui {

namespace {

lv_obj_t *g_track_label = nullptr;
lv_obj_t *g_artist_label = nullptr;
lv_obj_t *g_play_pause_label = nullptr;
bool g_is_playing = false;

void transport_cb(lv_event_t *e) {
    auto action = static_cast<spotify_client::Action>(
        reinterpret_cast<uintptr_t>(lv_event_get_user_data(e)));
    spotify_client::send(action);
}

void play_pause_cb(lv_event_t *e) {
    spotify_client::send(g_is_playing ? spotify_client::Action::Pause : spotify_client::Action::Play);
}

lv_obj_t *create_transport_btn(lv_obj_t *parent, const char *symbol, int size) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, size, size);
    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, symbol);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_28, 0);
    lv_obj_center(label);
    return btn;
}

} // namespace

void build(lv_obj_t *parent) {
    lv_obj_set_flex_flow(parent, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(parent, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(parent, 16, 0);

    g_track_label = lv_label_create(parent);
    lv_label_set_text(g_track_label, "Rien en cours de lecture");
    lv_obj_set_style_text_font(g_track_label, &lv_font_montserrat_28, 0);
    lv_obj_set_width(g_track_label, LV_PCT(90));
    lv_label_set_long_mode(g_track_label, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_align(g_track_label, LV_TEXT_ALIGN_CENTER, 0);

    g_artist_label = lv_label_create(parent);
    lv_label_set_text(g_artist_label, "");
    lv_obj_set_style_text_font(g_artist_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(g_artist_label, lv_palette_main(LV_PALETTE_GREY), 0);

    lv_obj_t *transport = lv_obj_create(parent);
    lv_obj_remove_style_all(transport);
    lv_obj_set_flex_flow(transport, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(transport, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(transport, 24, 0);
    lv_obj_set_size(transport, LV_SIZE_CONTENT, LV_SIZE_CONTENT);

    lv_obj_t *prev_btn = create_transport_btn(transport, LV_SYMBOL_PREV, 90);
    lv_obj_add_event_cb(prev_btn, transport_cb, LV_EVENT_CLICKED,
                         reinterpret_cast<void *>(static_cast<uintptr_t>(spotify_client::Action::Previous)));

    lv_obj_t *play_btn = create_transport_btn(transport, LV_SYMBOL_PLAY, 100);
    lv_obj_add_event_cb(play_btn, play_pause_cb, LV_EVENT_CLICKED, nullptr);
    g_play_pause_label = lv_obj_get_child(play_btn, 0);

    lv_obj_t *next_btn = create_transport_btn(transport, LV_SYMBOL_NEXT, 90);
    lv_obj_add_event_cb(next_btn, transport_cb, LV_EVENT_CLICKED,
                         reinterpret_cast<void *>(static_cast<uintptr_t>(spotify_client::Action::Next)));
}

void apply(const spotify_client::NowPlaying &now_playing) {
    if (!g_track_label) return;
    g_is_playing = now_playing.is_playing;

    if (now_playing.track.isEmpty()) {
        lv_label_set_text(g_track_label, "Rien en cours de lecture");
        lv_label_set_text(g_artist_label, "");
    } else {
        lv_label_set_text(g_track_label, now_playing.track.c_str());
        lv_label_set_text(g_artist_label, now_playing.artist.c_str());
    }

    lv_label_set_text(g_play_pause_label, g_is_playing ? LV_SYMBOL_PAUSE : LV_SYMBOL_PLAY);
}

} // namespace spotify_ui
