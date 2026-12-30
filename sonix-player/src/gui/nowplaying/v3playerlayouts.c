#include "v3playerlayouts.h"

#include <stdio.h>
#include <string.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/scrolltext.h"
#include "src/gui/shell/theme.h"
#include "src/system/audio/alsa-controls.h"
#include "src/system/core/lang.h"

static lv_obj_t *make_plain(lv_obj_t *parent) {
	lv_obj_t *o = lv_obj_create(parent);
	lv_obj_remove_style_all(o);
	lv_obj_set_scrollable(o, false);
	lv_obj_set_clickable(o, false);
	return o;
}

static lv_obj_t *make_icon_img(lv_obj_t *parent, const lv_image_dsc_t *src, int target_px) {
	lv_obj_t *img = lv_image_create(parent);
	lv_image_set_src(img, src);
	int side = src->header.w > src->header.h ? (int)src->header.w : (int)src->header.h;
	if (side > 0 && target_px > 0 && side != target_px) {
		lv_image_set_scale(img, (uint32_t)(LV_SCALE_NONE * target_px / side));
	}
	return img;
}

static lv_obj_t *make_skip10_btn(lv_obj_t *parent, const char *txt, lv_event_cb_t cb, void *user) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_remove_style_all(btn);
	lv_obj_set_size(btn, 36, 36);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(btn, theme()->surface, 0);
	lv_obj_set_style_bg_opa(btn, LV_OPA_80, 0);
	lv_obj_set_style_border_width(btn, 1, 0);
	lv_obj_set_style_border_color(btn, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(btn, LV_OPA_40, 0);
	lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user);

	lv_obj_t *lbl = lv_label_create(btn);
	lv_label_set_text(lbl, txt);
	lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(lbl, theme()->text_primary, 0);
	lv_obj_center(lbl);
	return btn;
}

static const struct {
	int id;
	const char *key;
} PICKER_ITEMS[13] = {
	{PLAYER_LAYOUT_STANDARD, "musicsettings_layout_standard"},
	{PLAYER_LAYOUT_ALTERNATIVE, "musicsettings_layout_alternative"},
	{PLAYER_LAYOUT_STUDIO, "musicsettings_layout_studio"},
	{PLAYER_LAYOUT_IMMERSIVE, "musicsettings_layout_immersive"},
	{PLAYER_LAYOUT_POSTER, "musicsettings_layout_poster"},
	{PLAYER_LAYOUT_ALBUM_ART_MAX, "musicsettings_layout_aam"},
	{PLAYER_LAYOUT_VINYL, "musicsettings_layout_vinyl"},
	{PLAYER_LAYOUT_STICKER, "musicsettings_layout_sticker"},
	{PLAYER_LAYOUT_AURA, "musicsettings_layout_aura"},
	{PLAYER_LAYOUT_HALO, "musicsettings_layout_halo"},
	{PLAYER_LAYOUT_CDWAVE, "musicsettings_layout_cdwave"},
	{PLAYER_LAYOUT_GALLERY, "musicsettings_layout_gallery"},
	{PLAYER_LAYOUT_PUNCH, "musicsettings_layout_punch"},
};

static void refresh_picker_marks(v3layouts_t *v) {
	if (!v || !v->picker_overlay) return;
	for (int i = 0; i < 13; i++) {
		bool active = (PICKER_ITEMS[i].id == v->active_layout);
		if (v->picker_rows[i]) {
			lv_obj_set_style_bg_color(v->picker_rows[i],
									  active ? theme()->accent : theme()->surface, 0);
			lv_obj_set_style_bg_opa(v->picker_rows[i], active ? LV_OPA_30 : LV_OPA_60, 0);
		}
		if (v->picker_checks[i]) {
			lv_label_set_text(v->picker_checks[i], active ? "\xE2\x9C\x93" : "");
			lv_obj_set_style_text_color(v->picker_checks[i], theme()->accent, 0);
		}
	}
}

static void theme_btn_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (!v) return;
	v3layouts_open_picker(v, (int)player_layout_get());
}

static void picker_close_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	v3layouts_close_picker(v);
}

static void picker_row_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	lv_obj_t *row = lv_event_get_current_target(e);
	if (!v || !row) return;
	for (int i = 0; i < 13; i++) {
		if (v->picker_rows[i] == row) {
			v->active_layout = PICKER_ITEMS[i].id;
			if (v->cb.on_pick_layout) v->cb.on_pick_layout(PICKER_ITEMS[i].id);
			refresh_picker_marks(v);
			v3layouts_close_picker(v);
			break;
		}
	}
}

static void aura_queue_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (v && v->cb.on_open_queue) v->cb.on_open_queue();
}

static void aura_lyrics_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (v && v->cb.on_toggle_lyrics) v->cb.on_toggle_lyrics();
}

static void aura_details_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (v && v->cb.on_open_details) v->cb.on_open_details();
}

static void aura_mode_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (v && v->cb.on_toggle_aura_mode) v->cb.on_toggle_aura_mode();
}

static lv_obj_t *make_micro_wave(lv_obj_t *parent) {
	static const uint8_t HEIGHTS[15] = {2, 4, 6, 3, 9, 5, 12, 7, 12, 5, 9, 3, 6, 4, 2};
	lv_obj_t *row = make_plain(parent);
	lv_obj_set_size(row, 88, 12);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	for (int i = 0; i < 15; i++) {
		lv_obj_t *bar = make_plain(row);
		lv_obj_set_size(bar, 2, HEIGHTS[i]);
		lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_bg_color(bar, lv_color_hex(0x9BA2B2), 0);
		lv_obj_set_style_bg_opa(bar, LV_OPA_50, 0);
	}
	return row;
}

static const char *aura_tab_label(const char *tr_key) {
	const char *s = tr(tr_key);
	if (s && s[0] && strcmp(s, tr_key) != 0) {
		return s;
	}
	const char *lang = lang_current();
	bool is_vi = (lang && strcmp(lang, "Vietnamese") == 0);
	if (strcmp(tr_key, "player_aura_list") == 0) {
		return is_vi ? "Danh sách" : "Queue";
	}
	if (strcmp(tr_key, "player_aura_lyrics") == 0) {
		return is_vi ? "Lời" : "Lyrics";
	}
	if (strcmp(tr_key, "details") == 0) {
		return is_vi ? "Chi tiết" : "Details";
	}
	return s ? s : tr_key;
}

static lv_obj_t *make_text_tab(lv_obj_t *parent, const char *tr_key, lv_event_cb_t cb, void *user) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_remove_style_all(btn);
	lv_obj_set_size(btn, LV_SIZE_CONTENT, 28);
	lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_hor(btn, 8, 0);
	lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user);

	lv_obj_t *lbl = lv_label_create(btn);
	lv_label_set_text(lbl, aura_tab_label(tr_key));
	lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
	return btn;
}

static void sync_aura_vol_knob(v3layouts_t *v) {
	if (!v || !v->aura_vol_bar || !v->aura_vol_knob) return;
	int pct = get_volume_percent();
	if (pct < 0) pct = 0;
	if (pct > 100) pct = 100;
	int bx = (int)lv_obj_get_x(v->aura_vol_bar);
	int by = (int)lv_obj_get_y(v->aura_vol_bar);
	int bw = (int)lv_obj_get_width(v->aura_vol_bar);
	int bh = (int)lv_obj_get_height(v->aura_vol_bar);
	if (bh <= 0) return;
	int ky = by + bh - (bh * pct) / 100 - 5;
	lv_obj_set_pos(v->aura_vol_knob, bx + bw / 2 - 5, ky);
}

static void halo_arc_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (!v || !v->halo_arc) return;
	lv_event_code_t code = lv_event_get_code(e);
	if (code == LV_EVENT_PRESSED) {
		v->halo_dragging = true;
	} else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
		v->halo_dragging = false;
		if (code == LV_EVENT_RELEASED && v->cb.on_seek_frac) {
			int val = (int)lv_arc_get_value(v->halo_arc);
			v->cb.on_seek_frac((double)val / 1000.0);
		}
	}
}

static void skip_back10_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (v && v->cb.on_skip_delta) v->cb.on_skip_delta(-10.0);
}

static void skip_fwd10_cb(lv_event_t *e) {
	v3layouts_t *v = lv_event_get_user_data(e);
	if (v && v->cb.on_skip_delta) v->cb.on_skip_delta(10.0);
}

void v3layouts_build(v3layouts_t *v, lv_obj_t *sheet, lv_obj_t *cover_panel,
					 lv_obj_t *cover_art_group, lv_obj_t *player_menu,
					 const v3layouts_cb_t *cb) {
	memset(v, 0, sizeof(*v));
	v->sheet = sheet;
	v->cover_panel = cover_panel;
	v->cover_art_group = cover_art_group;
	v->player_menu = player_menu;
	if (cb) v->cb = *cb;

	/* ---- Aura Circle (8) — Prime Design (Light & Dark) ---- */
	v->aura_fade = make_plain(sheet);
	lv_obj_set_style_bg_opa(v->aura_fade, LV_OPA_COVER, 0);
	lv_obj_set_style_bg_color(v->aura_fade, lv_color_black(), 0);
	lv_obj_set_style_bg_grad_color(v->aura_fade, lv_color_black(), 0);
	lv_obj_set_style_bg_grad_dir(v->aura_fade, LV_GRAD_DIR_VER, 0);
	lv_obj_set_style_bg_main_stop(v->aura_fade, 0, 0);
	lv_obj_set_style_bg_grad_stop(v->aura_fade, 95, 0);
	lv_obj_set_style_bg_main_opa(v->aura_fade, LV_OPA_TRANSP, 0);
	lv_obj_set_style_bg_grad_opa(v->aura_fade, LV_OPA_COVER, 0);
	lv_obj_set_hidden(v->aura_fade, true);

	/* Soft floating drop-shadow disc parked behind circular album art */
	v->aura_ring = make_plain(sheet);
	lv_obj_set_style_radius(v->aura_ring, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->aura_ring, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(v->aura_ring, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(v->aura_ring, 0, 0);
	lv_obj_set_style_shadow_width(v->aura_ring, 24, 0);
	lv_obj_set_style_shadow_offset_y(v->aura_ring, 6, 0);
	lv_obj_set_style_shadow_color(v->aura_ring, lv_color_black(), 0);
	lv_obj_set_style_shadow_opa(v->aura_ring, LV_OPA_40, 0);
	lv_obj_set_hidden(v->aura_ring, true);

	v->aura_now_pill = make_plain(sheet);
	lv_obj_set_size(v->aura_now_pill, LV_SIZE_CONTENT, 26);
	lv_obj_set_flex_flow(v->aura_now_pill, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(v->aura_now_pill, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_radius(v->aura_now_pill, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->aura_now_pill, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(v->aura_now_pill, LV_OPA_20, 0);
	lv_obj_set_style_border_width(v->aura_now_pill, 1, 0);
	lv_obj_set_style_border_color(v->aura_now_pill, lv_color_white(), 0);
	lv_obj_set_style_border_opa(v->aura_now_pill, LV_OPA_30, 0);
	lv_obj_set_style_pad_hor(v->aura_now_pill, 14, 0);
	lv_obj_set_style_pad_ver(v->aura_now_pill, 0, 0);
	v->aura_now_lbl = lv_label_create(v->aura_now_pill);
	lv_label_set_text(v->aura_now_lbl, tr("player_now_playing_pill"));
	lv_obj_set_style_text_font(v->aura_now_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->aura_now_lbl, lv_color_white(), 0);
	lv_obj_set_hidden(v->aura_now_pill, true);

	/* 1-tap Light (white) / Dark (black) toggle beside theme_btn */
	v->aura_mode_btn = lv_btn_create(sheet);
	lv_obj_remove_style_all(v->aura_mode_btn);
	lv_obj_set_size(v->aura_mode_btn, 34, 34);
	lv_obj_set_style_radius(v->aura_mode_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->aura_mode_btn, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(v->aura_mode_btn, LV_OPA_40, 0);
	lv_obj_set_style_border_width(v->aura_mode_btn, 1, 0);
	lv_obj_set_style_border_color(v->aura_mode_btn, lv_color_white(), 0);
	lv_obj_set_style_border_opa(v->aura_mode_btn, LV_OPA_30, 0);
	lv_obj_add_event_cb(v->aura_mode_btn, aura_mode_cb, LV_EVENT_CLICKED, v);
	v->aura_mode_dot = make_plain(v->aura_mode_btn);
	lv_obj_set_size(v->aura_mode_dot, 12, 12);
	lv_obj_set_style_radius(v->aura_mode_dot, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->aura_mode_dot, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(v->aura_mode_dot, LV_OPA_COVER, 0);
	lv_obj_center(v->aura_mode_dot);
	lv_obj_set_hidden(v->aura_mode_btn, true);

	v->aura_vol_bar = lv_bar_create(sheet);
	lv_bar_set_range(v->aura_vol_bar, 0, 100);
	lv_bar_set_value(v->aura_vol_bar, get_volume_percent(), LV_ANIM_OFF);
	lv_obj_set_style_radius(v->aura_vol_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
	lv_obj_set_style_bg_color(v->aura_vol_bar, lv_color_white(), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(v->aura_vol_bar, LV_OPA_30, LV_PART_MAIN);
	lv_obj_set_style_radius(v->aura_vol_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
	lv_obj_set_style_bg_color(v->aura_vol_bar, theme()->accent, LV_PART_INDICATOR);
	lv_obj_set_clickable(v->aura_vol_bar, false);
	lv_obj_set_hidden(v->aura_vol_bar, true);

	v->aura_vol_knob = make_plain(sheet);
	lv_obj_set_size(v->aura_vol_knob, 10, 10);
	lv_obj_set_style_radius(v->aura_vol_knob, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->aura_vol_knob, theme()->accent, 0);
	lv_obj_set_style_bg_opa(v->aura_vol_knob, LV_OPA_COVER, 0);
	lv_obj_set_hidden(v->aura_vol_knob, true);

	v->aura_vol_wave1 = lv_arc_create(sheet);
	lv_obj_remove_style_all(v->aura_vol_wave1);
	lv_obj_set_size(v->aura_vol_wave1, 14, 14);
	lv_arc_set_bg_angles(v->aura_vol_wave1, 225, 315);
	lv_obj_set_style_arc_width(v->aura_vol_wave1, 1, LV_PART_MAIN);
	lv_obj_set_style_arc_color(v->aura_vol_wave1, lv_color_white(), LV_PART_MAIN);
	lv_obj_set_style_arc_opa(v->aura_vol_wave1, LV_OPA_50, LV_PART_MAIN);
	lv_obj_set_clickable(v->aura_vol_wave1, false);
	lv_obj_set_hidden(v->aura_vol_wave1, true);

	v->aura_vol_wave2 = lv_arc_create(sheet);
	lv_obj_remove_style_all(v->aura_vol_wave2);
	lv_obj_set_size(v->aura_vol_wave2, 22, 22);
	lv_arc_set_bg_angles(v->aura_vol_wave2, 225, 315);
	lv_obj_set_style_arc_width(v->aura_vol_wave2, 1, LV_PART_MAIN);
	lv_obj_set_style_arc_color(v->aura_vol_wave2, lv_color_white(), LV_PART_MAIN);
	lv_obj_set_style_arc_opa(v->aura_vol_wave2, LV_OPA_30, LV_PART_MAIN);
	lv_obj_set_clickable(v->aura_vol_wave2, false);
	lv_obj_set_hidden(v->aura_vol_wave2, true);

	v->aura_wave_top = make_micro_wave(sheet);
	lv_obj_set_hidden(v->aura_wave_top, true);
	v->aura_wave_bot = make_micro_wave(sheet);
	lv_obj_set_hidden(v->aura_wave_bot, true);

	v->aura_bar = make_plain(sheet);
	lv_obj_set_flex_flow(v->aura_bar, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(v->aura_bar, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	v->aura_tab_queue = make_text_tab(v->aura_bar, "player_aura_list", aura_queue_cb, v);
	v->aura_tab_lyrics = make_text_tab(v->aura_bar, "player_aura_lyrics", aura_lyrics_cb, v);
	v->aura_tab_details = make_text_tab(v->aura_bar, "details", aura_details_cb, v);
	lv_obj_set_hidden(v->aura_bar, true);

	/* ---- Halo Arc (9) ---- */
	v->halo_arc = lv_arc_create(sheet);
	lv_arc_set_range(v->halo_arc, 0, 1000);
	lv_arc_set_bg_angles(v->halo_arc, 125, 55);
	lv_arc_set_value(v->halo_arc, 0);
	lv_obj_set_style_arc_width(v->halo_arc, 4, LV_PART_MAIN);
	lv_obj_set_style_arc_color(v->halo_arc, lv_color_hex(0x303642), LV_PART_MAIN);
	lv_obj_set_style_arc_width(v->halo_arc, 4, LV_PART_INDICATOR);
	lv_obj_set_style_arc_color(v->halo_arc, theme()->accent, LV_PART_INDICATOR);
	lv_obj_set_style_bg_opa(v->halo_arc, LV_OPA_TRANSP, 0);
	lv_obj_set_style_pad_all(v->halo_arc, 0, 0);
	lv_obj_set_style_bg_color(v->halo_arc, lv_color_white(), LV_PART_KNOB);
	lv_obj_set_style_pad_all(v->halo_arc, 2, LV_PART_KNOB);
	lv_obj_add_event_cb(v->halo_arc, halo_arc_cb, LV_EVENT_PRESSED, v);
	lv_obj_add_event_cb(v->halo_arc, halo_arc_cb, LV_EVENT_RELEASED, v);
	lv_obj_add_event_cb(v->halo_arc, halo_arc_cb, LV_EVENT_PRESS_LOST, v);
	lv_obj_set_hidden(v->halo_arc, true);

	v->halo_time_lbl = lv_label_create(sheet);
	lv_label_set_text(v->halo_time_lbl, "0:00");
	lv_obj_set_style_text_font(v->halo_time_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->halo_time_lbl, lv_color_hex(0xd0d8e4), 0);
	lv_obj_set_style_text_align(v->halo_time_lbl, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_hidden(v->halo_time_lbl, true);

	v->halo_next_bar = lv_btn_create(sheet);
	lv_obj_remove_style_all(v->halo_next_bar);
	lv_obj_set_style_radius(v->halo_next_bar, 14, 0);
	lv_obj_set_style_bg_color(v->halo_next_bar, lv_color_hex(0x14171e), 0);
	lv_obj_set_style_bg_opa(v->halo_next_bar, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(v->halo_next_bar, 1, 0);
	lv_obj_set_style_border_color(v->halo_next_bar, lv_color_white(), 0);
	lv_obj_set_style_border_opa(v->halo_next_bar, LV_OPA_10, 0);
	lv_obj_set_style_pad_hor(v->halo_next_bar, 12, 0);
	lv_obj_set_style_pad_row(v->halo_next_bar, 2, 0);
	lv_obj_set_flex_flow(v->halo_next_bar, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(v->halo_next_bar, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
	lv_obj_add_event_cb(v->halo_next_bar, aura_queue_cb, LV_EVENT_CLICKED, v);

	v->halo_next_hdr = lv_label_create(v->halo_next_bar);
	lv_label_set_text(v->halo_next_hdr, tr("player_next_up"));
	lv_obj_set_style_text_font(v->halo_next_hdr, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->halo_next_hdr, theme()->accent, 0);

	v->halo_next_title = lv_label_create(v->halo_next_bar);
	lv_label_set_text(v->halo_next_title, "");
	lv_obj_set_style_text_font(v->halo_next_title, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->halo_next_title, lv_color_white(), 0);
	lv_label_set_long_mode(v->halo_next_title, LV_LABEL_LONG_DOT);
	lv_obj_set_width(v->halo_next_title, lv_pct(100));
	lv_obj_set_hidden(v->halo_next_bar, true);

	/* ---- CD Wave (10) ---- */
	v->cd_hole_outer = make_plain(cover_art_group);
	lv_obj_set_size(v->cd_hole_outer, 44, 44);
	lv_obj_set_style_radius(v->cd_hole_outer, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->cd_hole_outer, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(v->cd_hole_outer, LV_OPA_50, 0);
	lv_obj_set_hidden(v->cd_hole_outer, true);

	v->cd_hole_inner = make_plain(cover_art_group);
	lv_obj_set_size(v->cd_hole_inner, 26, 26);
	lv_obj_set_style_radius(v->cd_hole_inner, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->cd_hole_inner, theme()->screen_bg, 0);
	lv_obj_set_style_bg_opa(v->cd_hole_inner, LV_OPA_COVER, 0);
	lv_obj_set_hidden(v->cd_hole_inner, true);

	v->cd_rew10_btn = make_skip10_btn(sheet, "-10", skip_back10_cb, v);
	v->cd_fwd10_btn = make_skip10_btn(sheet, "+10", skip_fwd10_cb, v);
	lv_obj_set_hidden(v->cd_rew10_btn, true);
	lv_obj_set_hidden(v->cd_fwd10_btn, true);

	/* ---- Gallery Card (11) ---- */
	v->gal_scrim = make_plain(sheet);
	lv_obj_set_style_bg_opa(v->gal_scrim, LV_OPA_COVER, 0);
	lv_obj_set_style_bg_color(v->gal_scrim, lv_color_black(), 0);
	lv_obj_set_style_bg_grad_color(v->gal_scrim, lv_color_black(), 0);
	lv_obj_set_style_bg_grad_dir(v->gal_scrim, LV_GRAD_DIR_VER, 0);
	lv_obj_set_style_bg_main_opa(v->gal_scrim, LV_OPA_TRANSP, 0);
	lv_obj_set_style_bg_grad_opa(v->gal_scrim, LV_OPA_90, 0);
	lv_obj_set_hidden(v->gal_scrim, true);

	v->gal_footer = make_plain(sheet);
	lv_obj_set_style_bg_color(v->gal_footer, theme()->surface, 0);
	lv_obj_set_style_bg_opa(v->gal_footer, LV_OPA_COVER, 0);
	lv_obj_set_hidden(v->gal_footer, true);

	v->gal_clock = lv_label_create(v->gal_footer);
	lv_label_set_text(v->gal_clock, "0:00 / 0:00");
	lv_obj_set_style_text_font(v->gal_clock, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->gal_clock, theme()->text_secondary, 0);
	lv_obj_set_style_text_align(v->gal_clock, LV_TEXT_ALIGN_RIGHT, 0);

	/* ---- Editorial / Punch (12) ---- */
	v->punch_top_sub = lv_label_create(sheet);
	lv_label_set_text(v->punch_top_sub, tr("player_playing_from"));
	lv_obj_set_style_text_font(v->punch_top_sub, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->punch_top_sub, lv_color_hex(0x8E95A2), 0);
	lv_obj_set_style_text_align(v->punch_top_sub, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_hidden(v->punch_top_sub, true);

	v->punch_top_album = lv_label_create(sheet);
	lv_label_set_text(v->punch_top_album, "");
	lv_obj_set_style_text_font(v->punch_top_album, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->punch_top_album, lv_color_white(), 0);
	lv_obj_set_style_text_align(v->punch_top_album, LV_TEXT_ALIGN_CENTER, 0);
	lv_label_set_long_mode(v->punch_top_album, LV_LABEL_LONG_DOT);
	lv_obj_set_hidden(v->punch_top_album, true);

	v->punch_metrics = make_plain(sheet);
	lv_obj_set_flex_flow(v->punch_metrics, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(v->punch_metrics, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *m_left = make_plain(v->punch_metrics);
	lv_obj_set_size(m_left, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(m_left, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(m_left, 1, 0);
	lv_obj_set_flex_align(m_left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
	v->punch_track_hdr = lv_label_create(m_left);
	lv_label_set_text(v->punch_track_hdr, tr("player_track_num"));
	lv_obj_set_style_text_font(v->punch_track_hdr, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->punch_track_hdr, lv_color_hex(0x8E95A2), 0);
	v->punch_track_val = lv_label_create(m_left);
	lv_label_set_text(v->punch_track_val, "1 / 1");
	lv_obj_set_style_text_font(v->punch_track_val, &font_ui_24, 0);
	lv_obj_set_style_text_color(v->punch_track_val, lv_color_white(), 0);

	lv_obj_t *m_right = make_plain(v->punch_metrics);
	lv_obj_set_size(m_right, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(m_right, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(m_right, 1, 0);
	lv_obj_set_flex_align(m_right, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
	v->punch_left_hdr = lv_label_create(m_right);
	lv_label_set_text(v->punch_left_hdr, tr("player_time_left"));
	lv_obj_set_style_text_font(v->punch_left_hdr, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->punch_left_hdr, lv_color_hex(0x8E95A2), 0);
	v->punch_left_val = lv_label_create(m_right);
	lv_label_set_text(v->punch_left_val, "0:00");
	lv_obj_set_style_text_font(v->punch_left_val, &font_ui_24, 0);
	lv_obj_set_style_text_color(v->punch_left_val, lv_color_white(), 0);
	lv_obj_set_hidden(v->punch_metrics, true);

	v->punch_next_bar = lv_btn_create(sheet);
	lv_obj_remove_style_all(v->punch_next_bar);
	lv_obj_set_style_bg_color(v->punch_next_bar, lv_color_hex(0x0D0F13), 0);
	lv_obj_set_style_bg_opa(v->punch_next_bar, LV_OPA_COVER, 0);
	lv_obj_set_style_border_side(v->punch_next_bar, LV_BORDER_SIDE_TOP, 0);
	lv_obj_set_style_border_width(v->punch_next_bar, 1, 0);
	lv_obj_set_style_border_color(v->punch_next_bar, lv_color_hex(0x232730), 0);
	lv_obj_set_style_pad_hor(v->punch_next_bar, 12, 0);
	lv_obj_set_style_pad_column(v->punch_next_bar, 10, 0);
	lv_obj_set_flex_flow(v->punch_next_bar, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(v->punch_next_bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_add_event_cb(v->punch_next_bar, aura_queue_cb, LV_EVENT_CLICKED, v);

	v->punch_next_badge = make_plain(v->punch_next_bar);
	lv_obj_set_size(v->punch_next_badge, 26, 26);
	lv_obj_set_style_radius(v->punch_next_badge, 6, 0);
	lv_obj_set_style_bg_color(v->punch_next_badge, theme()->accent, 0);
	lv_obj_set_style_bg_opa(v->punch_next_badge, LV_OPA_COVER, 0);
	lv_obj_t *nb_dot = make_plain(v->punch_next_badge);
	lv_obj_set_size(nb_dot, 8, 8);
	lv_obj_set_style_radius(nb_dot, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(nb_dot, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(nb_dot, LV_OPA_COVER, 0);
	lv_obj_center(nb_dot);

	lv_obj_t *next_mid = make_plain(v->punch_next_bar);
	lv_obj_set_flex_grow(next_mid, 1);
	lv_obj_set_height(next_mid, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(next_mid, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(next_mid, 1, 0);
	v->punch_next_hdr = lv_label_create(next_mid);
	lv_label_set_text(v->punch_next_hdr, tr("player_next_up"));
	lv_obj_set_style_text_font(v->punch_next_hdr, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->punch_next_hdr, lv_color_hex(0x8E95A2), 0);
	v->punch_next_title = lv_label_create(next_mid);
	lv_label_set_text(v->punch_next_title, "—");
	lv_obj_set_style_text_font(v->punch_next_title, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->punch_next_title, lv_color_white(), 0);
	lv_label_set_long_mode(v->punch_next_title, LV_LABEL_LONG_DOT);
	lv_obj_set_width(v->punch_next_title, lv_pct(100));

	v->punch_view_all = lv_label_create(v->punch_next_bar);
	lv_label_set_text(v->punch_view_all, tr("player_view_all"));
	lv_obj_set_style_text_font(v->punch_view_all, &font_ui_14, 0);
	lv_obj_set_style_text_color(v->punch_view_all, theme()->accent, 0);
	lv_obj_set_hidden(v->punch_next_bar, true);

	/* ---- Quick Theme Button (top-right corner of player screen) ---- */
	v->theme_btn = lv_btn_create(sheet);
	lv_obj_remove_style_all(v->theme_btn);
	lv_obj_set_size(v->theme_btn, 36, 36);
	lv_obj_set_style_radius(v->theme_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(v->theme_btn, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(v->theme_btn, LV_OPA_40, 0);
	lv_obj_set_style_border_width(v->theme_btn, 1, 0);
	lv_obj_set_style_border_color(v->theme_btn, lv_color_white(), 0);
	lv_obj_set_style_border_opa(v->theme_btn, LV_OPA_20, 0);
	lv_obj_align(v->theme_btn, LV_ALIGN_TOP_RIGHT, -10, 8);
	lv_obj_add_event_cb(v->theme_btn, theme_btn_cb, LV_EVENT_CLICKED, v);
	v->theme_btn_icon = make_icon_img(v->theme_btn, &icon_monitor, 18);
	lv_obj_set_style_image_recolor(v->theme_btn_icon, lv_color_white(), 0);
	lv_obj_set_style_image_recolor_opa(v->theme_btn_icon, LV_OPA_COVER, 0);
	lv_obj_center(v->theme_btn_icon);

	/* ---- Live Theme Picker Overlay ---- */
	v->picker_overlay = lv_obj_create(sheet);
	lv_obj_remove_style_all(v->picker_overlay);
	lv_obj_set_size(v->picker_overlay, lv_pct(100), lv_pct(100));
	lv_obj_set_pos(v->picker_overlay, 0, 0);
	lv_obj_set_style_bg_color(v->picker_overlay, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(v->picker_overlay, LV_OPA_70, 0);
	lv_obj_set_clickable(v->picker_overlay, true);
	lv_obj_add_event_cb(v->picker_overlay, picker_close_cb, LV_EVENT_CLICKED, v);
	lv_obj_set_hidden(v->picker_overlay, true);

	lv_obj_t *card = lv_obj_create(v->picker_overlay);
	lv_obj_remove_style_all(card);
	lv_obj_set_size(card, 276, 368);
	lv_obj_center(card);
	lv_obj_set_style_radius(card, 20, 0);
	lv_obj_set_style_bg_color(card, theme()->panel, 0);
	lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(card, 1, 0);
	lv_obj_set_style_border_color(card, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(card, LV_OPA_20, 0);
	lv_obj_set_style_pad_all(card, 14, 0);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(card, 8, 0);
	lv_obj_set_clickable(card, true);

	lv_obj_t *hdr = make_plain(card);
	lv_obj_set_size(hdr, lv_pct(100), 30);
	lv_obj_t *title = lv_label_create(hdr);
	lv_label_set_text(title, tr("player_theme"));
	lv_obj_set_style_text_font(title, &font_ui_18, 0);
	lv_obj_set_style_text_color(title, theme()->text_primary, 0);
	lv_obj_align(title, LV_ALIGN_LEFT_MID, 2, 0);

	lv_obj_t *xbtn = lv_btn_create(hdr);
	lv_obj_remove_style_all(xbtn);
	lv_obj_set_size(xbtn, 30, 30);
	lv_obj_align(xbtn, LV_ALIGN_RIGHT_MID, 0, 0);
	lv_obj_add_event_cb(xbtn, picker_close_cb, LV_EVENT_CLICKED, v);
	lv_obj_t *xic = make_icon_img(xbtn, &icon_close, 16);
	lv_obj_add_style(xic, &theme_style_icon, 0);
	lv_obj_center(xic);

	v->picker_list = lv_obj_create(card);
	lv_obj_remove_style_all(v->picker_list);
	lv_obj_set_size(v->picker_list, lv_pct(100), 302);
	lv_obj_set_flex_flow(v->picker_list, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(v->picker_list, 6, 0);
	lv_obj_set_scrollable(v->picker_list, true);
	lv_obj_set_scrollbar_mode(v->picker_list, LV_SCROLLBAR_MODE_AUTO);

	for (int i = 0; i < 13; i++) {
		lv_obj_t *row = lv_btn_create(v->picker_list);
		lv_obj_remove_style_all(row);
		lv_obj_set_size(row, lv_pct(100), 40);
		lv_obj_set_style_radius(row, 12, 0);
		lv_obj_set_style_pad_hor(row, 14, 0);
		lv_obj_set_style_bg_color(row, theme()->surface, 0);
		lv_obj_set_style_bg_opa(row, LV_OPA_60, 0);
		lv_obj_add_event_cb(row, picker_row_cb, LV_EVENT_CLICKED, v);

		lv_obj_t *lbl = lv_label_create(row);
		lv_label_set_text(lbl, tr(PICKER_ITEMS[i].key));
		lv_obj_set_style_text_font(lbl, &font_ui_16, 0);
		lv_obj_set_style_text_color(lbl, theme()->text_primary, 0);
		lv_obj_align(lbl, LV_ALIGN_LEFT_MID, 0, 0);

		lv_obj_t *chk = lv_label_create(row);
		lv_label_set_text(chk, "");
		lv_obj_set_style_text_font(chk, &font_ui_18, 0);
		lv_obj_align(chk, LV_ALIGN_RIGHT_MID, 0, 0);

		v->picker_rows[i] = row;
		v->picker_checks[i] = chk;
	}
}

void v3layouts_hide_all(v3layouts_t *v) {
	if (!v) return;
	v->aura_up = false;
	v->halo_up = false;
	v->cdwave_up = false;
	v->gallery_up = false;
	v->punch_up = false;
	if (v->aura_ring) lv_obj_set_hidden(v->aura_ring, true);
	if (v->aura_fade) lv_obj_set_hidden(v->aura_fade, true);
	if (v->aura_now_pill) lv_obj_set_hidden(v->aura_now_pill, true);
	if (v->aura_mode_btn) lv_obj_set_hidden(v->aura_mode_btn, true);
	if (v->aura_vol_bar) lv_obj_set_hidden(v->aura_vol_bar, true);
	if (v->aura_vol_knob) lv_obj_set_hidden(v->aura_vol_knob, true);
	if (v->aura_vol_wave1) lv_obj_set_hidden(v->aura_vol_wave1, true);
	if (v->aura_vol_wave2) lv_obj_set_hidden(v->aura_vol_wave2, true);
	if (v->aura_wave_top) lv_obj_set_hidden(v->aura_wave_top, true);
	if (v->aura_wave_bot) lv_obj_set_hidden(v->aura_wave_bot, true);
	if (v->aura_bar) lv_obj_set_hidden(v->aura_bar, true);
	if (v->halo_arc) lv_obj_set_hidden(v->halo_arc, true);
	if (v->halo_time_lbl) lv_obj_set_hidden(v->halo_time_lbl, true);
	if (v->halo_next_bar) lv_obj_set_hidden(v->halo_next_bar, true);
	if (v->cd_hole_outer) lv_obj_set_hidden(v->cd_hole_outer, true);
	if (v->cd_hole_inner) lv_obj_set_hidden(v->cd_hole_inner, true);
	if (v->cd_rew10_btn) lv_obj_set_hidden(v->cd_rew10_btn, true);
	if (v->cd_fwd10_btn) lv_obj_set_hidden(v->cd_fwd10_btn, true);
	if (v->gal_scrim) lv_obj_set_hidden(v->gal_scrim, true);
	if (v->gal_footer) lv_obj_set_hidden(v->gal_footer, true);
	if (v->punch_top_sub) lv_obj_set_hidden(v->punch_top_sub, true);
	if (v->punch_top_album) lv_obj_set_hidden(v->punch_top_album, true);
	if (v->punch_metrics) lv_obj_set_hidden(v->punch_metrics, true);
	if (v->punch_next_bar) lv_obj_set_hidden(v->punch_next_bar, true);
}

bool v3layouts_any_up(const v3layouts_t *v) {
	return v && (v->aura_up || v->halo_up || v->cdwave_up || v->gallery_up || v->punch_up);
}

void v3layouts_set_aura_light(v3layouts_t *v, bool light) {
	if (!v) return;
	v->aura_light = light;
	lv_color_t bg = light ? lv_color_white() : lv_color_black();
	lv_color_t ink = light ? lv_color_hex(0x111318) : lv_color_white();
	lv_color_t wave_col = light ? lv_color_hex(0xA4ACB8) : lv_color_hex(0x8E96A4);
	lv_opa_t wave_opa = light ? LV_OPA_70 : LV_OPA_40;

	if (v->aura_fade) {
		lv_obj_set_style_bg_color(v->aura_fade, bg, 0);
		lv_obj_set_style_bg_grad_color(v->aura_fade, bg, 0);
	}
	if (v->aura_ring) {
		lv_obj_set_style_shadow_opa(v->aura_ring, light ? LV_OPA_30 : LV_OPA_60, 0);
	}
	if (v->aura_vol_bar) {
		lv_obj_set_style_bg_color(v->aura_vol_bar, light ? lv_color_hex(0xC8CDD6) : lv_color_white(), LV_PART_MAIN);
		lv_obj_set_style_bg_opa(v->aura_vol_bar, light ? LV_OPA_COVER : LV_OPA_30, LV_PART_MAIN);
		lv_obj_set_style_bg_color(v->aura_vol_bar, theme()->accent, LV_PART_INDICATOR);
	}
	if (v->aura_vol_knob) {
		lv_obj_set_style_bg_color(v->aura_vol_knob, theme()->accent, 0);
	}
	if (v->aura_vol_wave1) lv_obj_set_style_arc_color(v->aura_vol_wave1, lv_color_white(), LV_PART_MAIN);
	if (v->aura_vol_wave2) lv_obj_set_style_arc_color(v->aura_vol_wave2, lv_color_white(), LV_PART_MAIN);
	lv_obj_t *waves[2] = {v->aura_wave_top, v->aura_wave_bot};
	for (int w = 0; w < 2; w++) {
		if (!waves[w]) continue;
		uint32_t cnt = lv_obj_get_child_count(waves[w]);
		for (uint32_t i = 0; i < cnt; i++) {
			lv_obj_t *b = lv_obj_get_child(waves[w], (int32_t)i);
			if (b) {
				lv_obj_set_style_bg_color(b, wave_col, 0);
				lv_obj_set_style_bg_opa(b, wave_opa, 0);
			}
		}
	}
	lv_obj_t *tabs[3] = {v->aura_tab_queue, v->aura_tab_lyrics, v->aura_tab_details};
	for (int i = 0; i < 3; i++) {
		if (!tabs[i]) continue;
		lv_obj_t *tl = lv_obj_get_child(tabs[i], 0);
		if (tl) lv_obj_set_style_text_color(tl, ink, 0);
	}
	if (v->aura_mode_btn) {
		lv_obj_set_style_bg_color(v->aura_mode_btn, light ? lv_color_white() : lv_color_black(), 0);
		lv_obj_set_style_bg_opa(v->aura_mode_btn, light ? LV_OPA_80 : LV_OPA_50, 0);
		lv_obj_set_style_border_color(v->aura_mode_btn, light ? lv_color_hex(0x111318) : lv_color_white(), 0);
	}
	if (v->aura_mode_dot) {
		lv_obj_set_style_bg_color(v->aura_mode_dot, light ? lv_color_hex(0x111318) : lv_color_white(), 0);
	}
}

void v3layouts_apply_theme(v3layouts_t *v, int active_layout) {
	if (!v) return;
	v->active_layout = active_layout;
	v3layouts_set_aura_light(v, v->aura_light);
	if (v->halo_arc) lv_obj_set_style_arc_color(v->halo_arc, theme()->accent, LV_PART_INDICATOR);
	if (v->halo_next_hdr) lv_obj_set_style_text_color(v->halo_next_hdr, theme()->accent, 0);
	if (v->cd_hole_inner) lv_obj_set_style_bg_color(v->cd_hole_inner, theme()->screen_bg, 0);
	if (v->gal_footer) lv_obj_set_style_bg_color(v->gal_footer, theme()->surface, 0);
	if (v->gal_clock) lv_obj_set_style_text_color(v->gal_clock, theme()->text_secondary, 0);
	if (v->punch_next_badge) lv_obj_set_style_bg_color(v->punch_next_badge, theme()->accent, 0);
	if (v->punch_view_all) lv_obj_set_style_text_color(v->punch_view_all, theme()->accent, 0);
	refresh_picker_marks(v);
}

void v3layouts_place_theme_btn(v3layouts_t *v, int active_layout, bool visible) {
	if (!v || !v->theme_btn) return;
	v->active_layout = active_layout;
	if (!visible) {
		lv_obj_set_hidden(v->theme_btn, true);
		return;
	}
	if (active_layout == PLAYER_LAYOUT_ALBUM_ART_MAX) {
		lv_obj_align(v->theme_btn, LV_ALIGN_BOTTOM_RIGHT, -10, -56);
	} else if (active_layout == PLAYER_LAYOUT_STICKER) {
		lv_obj_align(v->theme_btn, LV_ALIGN_TOP_LEFT, 10, 8);
	} else if (active_layout == PLAYER_LAYOUT_STUDIO || active_layout == PLAYER_LAYOUT_GALLERY) {
		lv_obj_align(v->theme_btn, LV_ALIGN_TOP_RIGHT, -10, 10);
	} else {
		lv_obj_align(v->theme_btn, LV_ALIGN_TOP_RIGHT, -10, 8);
	}
	lv_obj_set_hidden(v->theme_btn, false);
	lv_obj_move_foreground(v->theme_btn);
}

void v3layouts_set_theme_btn_visible(v3layouts_t *v, bool visible) {
	v3layouts_place_theme_btn(v, v ? v->active_layout : 0, visible);
}

void v3layouts_open_picker(v3layouts_t *v, int active_layout) {
	if (!v || !v->picker_overlay) return;
	v->active_layout = active_layout;
	refresh_picker_marks(v);
	lv_obj_set_hidden(v->picker_overlay, false);
	lv_obj_move_foreground(v->picker_overlay);
}

void v3layouts_close_picker(v3layouts_t *v) {
	if (!v || !v->picker_overlay) return;
	lv_obj_set_hidden(v->picker_overlay, true);
}

bool v3layouts_picker_is_open(const v3layouts_t *v) {
	return v && v->picker_overlay && !lv_obj_is_hidden(v->picker_overlay);
}

void v3layouts_set_next_track(v3layouts_t *v, const char *title) {
	if (!v) return;
	const char *shown = (title && title[0]) ? title : "—";
	if (v->halo_next_title) lv_label_set_text(v->halo_next_title, shown);
	if (v->punch_next_title) lv_label_set_text(v->punch_next_title, shown);
}

void v3layouts_update_progress(v3layouts_t *v, int value_0_1000,
							   const char *elapsed, const char *total) {
	if (!v) return;
	if (v->aura_up && v->aura_vol_bar) {
		lv_bar_set_value(v->aura_vol_bar, get_volume_percent(), LV_ANIM_OFF);
		sync_aura_vol_knob(v);
	}
	if (v->halo_up && v->halo_arc && !v->halo_dragging) {
		if (value_0_1000 < 0) value_0_1000 = 0;
		if (value_0_1000 > 1000) value_0_1000 = 1000;
		lv_arc_set_value(v->halo_arc, value_0_1000);
	}
	if (v->halo_up && v->halo_time_lbl && elapsed) {
		lv_label_set_text(v->halo_time_lbl, elapsed);
	}
	if (v->gallery_up && v->gal_clock && elapsed && total) {
		char buf[40];
		snprintf(buf, sizeof(buf), "%s / %s", elapsed, total);
		lv_label_set_text(v->gal_clock, buf);
	}
}

void v3layouts_place_aura(v3layouts_t *v, int w, int h, int art_y, int art_side) {
	v->aura_up = true;
	v3layouts_set_aura_light(v, v->aura_light);
	if (v->aura_fade) {
		lv_obj_set_pos(v->aura_fade, 0, art_y + art_side / 3);
		lv_obj_set_size(v->aura_fade, w, h - (art_y + art_side / 3));
		lv_obj_set_hidden(v->aura_fade, false);
		lv_obj_move_background(v->aura_fade);
	}
	if (v->aura_ring) {
		lv_obj_set_size(v->aura_ring, art_side, art_side);
		lv_obj_set_pos(v->aura_ring, (w - art_side) / 2, art_y);
		lv_obj_set_hidden(v->aura_ring, false);
	}
	if (v->aura_now_pill) {
		lv_obj_align(v->aura_now_pill, LV_ALIGN_TOP_MID, 0, 12);
		lv_obj_set_hidden(v->aura_now_pill, false);
		lv_obj_move_foreground(v->aura_now_pill);
	}
	if (v->aura_mode_btn) {
		lv_obj_align(v->aura_mode_btn, LV_ALIGN_TOP_RIGHT, -52, 9);
		lv_obj_set_hidden(v->aura_mode_btn, false);
		lv_obj_move_foreground(v->aura_mode_btn);
	}
	if (v->aura_vol_bar) {
		int bar_h = 86;
		int bx = 18;
		int by = art_y + (art_side - bar_h) / 2 + 6;
		lv_obj_set_size(v->aura_vol_bar, 3, bar_h);
		lv_obj_set_pos(v->aura_vol_bar, bx, by);
		lv_bar_set_value(v->aura_vol_bar, get_volume_percent(), LV_ANIM_OFF);
		lv_obj_set_hidden(v->aura_vol_bar, false);
		lv_obj_move_foreground(v->aura_vol_bar);
		if (v->aura_vol_knob) {
			lv_obj_set_hidden(v->aura_vol_knob, false);
			sync_aura_vol_knob(v);
			lv_obj_move_foreground(v->aura_vol_knob);
		}
		if (v->aura_vol_wave1) {
			lv_obj_set_pos(v->aura_vol_wave1, bx + 1 - 7, by - 12);
			lv_obj_set_hidden(v->aura_vol_wave1, false);
			lv_obj_move_foreground(v->aura_vol_wave1);
		}
		if (v->aura_vol_wave2) {
			lv_obj_set_pos(v->aura_vol_wave2, bx + 1 - 11, by - 16);
			lv_obj_set_hidden(v->aura_vol_wave2, false);
			lv_obj_move_foreground(v->aura_vol_wave2);
		}
	}
	if (v->aura_wave_top) {
		lv_obj_set_pos(v->aura_wave_top, (w - 88) / 2, art_y + art_side + 10);
		lv_obj_set_hidden(v->aura_wave_top, false);
		lv_obj_move_foreground(v->aura_wave_top);
	}
	if (v->aura_wave_bot) {
		lv_obj_set_pos(v->aura_wave_bot, (w - 88) / 2, art_y + art_side + 72);
		lv_obj_set_hidden(v->aura_wave_bot, false);
		lv_obj_move_foreground(v->aura_wave_bot);
	}
	if (v->aura_bar) {
		lv_obj_set_size(v->aura_bar, w - 24, 30);
		lv_obj_set_pos(v->aura_bar, 12, h - 36);
		lv_obj_set_hidden(v->aura_bar, false);
		lv_obj_move_foreground(v->aura_bar);
	}
	if (v->theme_btn) lv_obj_move_foreground(v->theme_btn);
}

void v3layouts_place_halo(v3layouts_t *v, int w, int h, int art_y, int art_side) {
	v->halo_up = true;
	int arc_d = art_side + 36;
	int arc_x = (w - arc_d) / 2;
	int arc_y = art_y - (arc_d - art_side) / 2;
	if (v->halo_arc) {
		lv_obj_set_size(v->halo_arc, arc_d, arc_d);
		lv_obj_set_pos(v->halo_arc, arc_x, arc_y);
		lv_obj_set_hidden(v->halo_arc, false);
		lv_obj_move_foreground(v->halo_arc);
	}
	if (v->halo_time_lbl) {
		lv_obj_set_width(v->halo_time_lbl, 80);
		lv_obj_set_pos(v->halo_time_lbl, (w - 80) / 2, arc_y + arc_d - 14);
		lv_obj_set_hidden(v->halo_time_lbl, false);
		lv_obj_move_foreground(v->halo_time_lbl);
	}
	if (v->halo_next_bar) {
		lv_obj_set_size(v->halo_next_bar, w - 28, 48);
		lv_obj_set_pos(v->halo_next_bar, 14, h - 58);
		lv_obj_set_hidden(v->halo_next_bar, false);
		lv_obj_move_foreground(v->halo_next_bar);
	}
	if (v->theme_btn) lv_obj_move_foreground(v->theme_btn);
}

void v3layouts_place_cdwave(v3layouts_t *v, int w, int h, int art_y, int art_side) {
	(void)art_y; (void)art_side;
	v->cdwave_up = true;
	if (v->cd_hole_outer) {
		lv_obj_center(v->cd_hole_outer);
		lv_obj_set_hidden(v->cd_hole_outer, false);
		lv_obj_move_foreground(v->cd_hole_outer);
	}
	if (v->cd_hole_inner) {
		lv_obj_center(v->cd_hole_inner);
		lv_obj_set_hidden(v->cd_hole_inner, false);
		lv_obj_move_foreground(v->cd_hole_inner);
	}
	int cy = h - 50;
	if (v->cd_rew10_btn) {
		if (lv_obj_get_parent(v->cd_rew10_btn) == v->sheet) {
			lv_obj_set_pos(v->cd_rew10_btn, 14, cy - 18);
		}
		lv_obj_set_hidden(v->cd_rew10_btn, false);
		lv_obj_move_foreground(v->cd_rew10_btn);
	}
	if (v->cd_fwd10_btn) {
		if (lv_obj_get_parent(v->cd_fwd10_btn) == v->sheet) {
			lv_obj_set_pos(v->cd_fwd10_btn, w - 50, cy - 18);
		}
		lv_obj_set_hidden(v->cd_fwd10_btn, false);
		lv_obj_move_foreground(v->cd_fwd10_btn);
	}
	if (v->theme_btn) lv_obj_move_foreground(v->theme_btn);
}

void v3layouts_place_gallery(v3layouts_t *v, int w, int h, int footer_h) {
	v->gallery_up = true;
	int cover_h = h - footer_h;
	if (v->gal_scrim) {
		lv_obj_set_pos(v->gal_scrim, 0, cover_h - 148);
		lv_obj_set_size(v->gal_scrim, w, 148);
		lv_obj_set_hidden(v->gal_scrim, false);
		lv_obj_move_foreground(v->gal_scrim);
	}
	if (v->gal_footer) {
		lv_obj_set_pos(v->gal_footer, 0, cover_h);
		lv_obj_set_size(v->gal_footer, w, footer_h);
		lv_obj_set_hidden(v->gal_footer, false);
		lv_obj_move_foreground(v->gal_footer);
	}
	if (v->gal_clock) {
		lv_obj_set_width(v->gal_clock, 96);
		lv_obj_align(v->gal_clock, LV_ALIGN_RIGHT_MID, -14, 0);
	}
	if (v->theme_btn) lv_obj_move_foreground(v->theme_btn);
}

void v3layouts_place_punch(v3layouts_t *v, int w, int h, int art_y, int art_side) {
	(void)art_y;
	(void)art_side;
	v->punch_up = true;
	if (v->punch_top_sub) {
		lv_obj_set_hidden(v->punch_top_sub, true);
	}
	if (v->punch_top_album) {
		lv_obj_set_hidden(v->punch_top_album, true);
	}
	if (v->punch_metrics) {
		lv_obj_set_hidden(v->punch_metrics, true);
	}
	if (v->punch_next_bar) {
		lv_obj_set_size(v->punch_next_bar, w, 46);
		lv_obj_set_pos(v->punch_next_bar, 0, h - 46);
		lv_obj_set_hidden(v->punch_next_bar, false);
		lv_obj_move_foreground(v->punch_next_bar);
	}
	if (v->theme_btn) lv_obj_move_foreground(v->theme_btn);
}

void v3layouts_update_punch_meta(v3layouts_t *v, const char *album, int pos, int count,
								 const char *remain_str) {
	if (!v || !v->punch_up) return;
	if (v->punch_top_album) {
		lv_label_set_text(v->punch_top_album, (album && album[0]) ? album : "—");
	}
	if (v->punch_track_val) {
		char buf[32];
		if (count > 0 && pos > 0) snprintf(buf, sizeof(buf), "%d / %d", pos, count);
		else snprintf(buf, sizeof(buf), "—");
		lv_label_set_text(v->punch_track_val, buf);
	}
	if (v->punch_left_val && remain_str) {
		lv_label_set_text(v->punch_left_val, remain_str);
	}
}
