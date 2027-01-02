#include "homescreen.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "src/gui/board_profile.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/settings/glassbgpage.h"
#include "src/gui/settings/ota_auto.h"
#include "src/gui/settings/screensaver.h"
#include "src/gui/shell/gestures.h"
#include "src/gui/shell/glassbg.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/keyboard.h"
#include "src/gui/shell/main_menu.h"
#include "src/gui/shell/scrolltext.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/gui/video/videoplayer_ui.h"
#include "src/system/addons/addons.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"
#include "src/system/core/utils.h"
#include "src/system/device/clock.h"
#include "src/system/device/power.h"
#include "src/system/playback/device_state.h"

lv_obj_t *homescreen_screen;
lv_obj_t *homescreen_settings_screen;

#define HS_SWIPE_MIN_PX 38
#define HS_TOP_EDGE_GUARD_PX 28
#define HS_DTAP_MAX_MS 420
#define HS_DTAP_MAX_DIST_PX 44
#define HS_DTAP_TAP_SLOP_PX 16

enum {
	HS_CLOCK_A = 0, // Modern horizontal
	HS_CLOCK_B = 1, // 2-line colorful
	HS_CLOCK_C = 2, // Analog dial + digital
	HS_CLOCK_COUNT = 3,
};

enum {
	HS_MODE_WALLPAPER = 0,
	HS_MODE_ALBUM = 1,
	HS_MODE_VISUALIZER = 2,
	HS_MODE_BLACK = 3,
	HS_MODE_COUNT = 4,
};

enum {
	HS_POS_TOP = 0,
	HS_POS_CENTER = 1,
	HS_POS_BOTTOM = 2,
	HS_POS_COUNT = 3,
};

enum {
	HS_HALIGN_LEFT = 0,
	HS_HALIGN_CENTER = 1,
	HS_HALIGN_RIGHT = 2,
	HS_HALIGN_COUNT = 3,
};

enum {
	HS_SIZE_SMALL = 0,
	HS_SIZE_MEDIUM = 1,
	HS_SIZE_LARGE = 2,
	HS_SIZE_COUNT = 3,
};

enum {
	HS_CBG_GLASS = 0,
	HS_CBG_SOLID = 1,
	HS_CBG_CLEAR = 2,
	HS_CBG_ACCENT = 3,
	HS_CBG_COUNT = 4,
};

enum {
	HS_PLAYER_SWIPE_OFF = 0,
	HS_PLAYER_SWIPE_DOWN = 1,
	HS_PLAYER_SWIPE_RIGHT = 2,
	HS_PLAYER_SWIPE_LEFT = 3,
	HS_PLAYER_SWIPE_UP = 4,
	HS_PLAYER_SWIPE_COUNT = 5,
};

// ---------------------------------------------------------------------------
// State & config
// ---------------------------------------------------------------------------

static int panel_w = 320, panel_h = 480;
static bool hs_enabled = true;
static bool hs_wake_lock = true;
static bool hs_double_tap_sleep = true;
static int hs_mode = HS_MODE_WALLPAPER;
static bool hs_clock_widget = true;
static int hs_clock_style = HS_CLOCK_A;
static int hs_clock_pos = HS_POS_TOP;
static int hs_clock_align = HS_HALIGN_CENTER;
static int hs_clock_size = HS_SIZE_MEDIUM;
static int hs_clock_bg = HS_CBG_GLASS;
static bool hs_show_seconds = false;
static char hs_plugin_subline_owner[48];
static char hs_plugin_subline_text[128];
static uint32_t hs_plugin_subline_rgb;
static char hs_custom_text[128];
static bool hs_mini_player_on = true;
static int hs_player_swipe_dir = HS_PLAYER_SWIPE_DOWN;

// Unified Home Screen visual container (shared between homescreen_screen and
// hs_lock_overlay on lv_layer_top())
static lv_obj_t *hs_content;
static lv_obj_t *hs_media_host;
static lv_obj_t *hs_cue;
static lv_obj_t *hs_lock_overlay;
static bool hs_media_active;
static bool hs_media_viz;
static bool hs_media_screen_on;

// Home screen widgets
static lv_obj_t *hs_bg_img;
static lv_obj_t *hs_scrim;
static lv_obj_t *hs_top_strip;
static lv_obj_t *hs_ota_pill;
static lv_obj_t *hs_ota_lbl;
static lv_obj_t *hs_ota_skip_btn;
static int hs_ota_tick_div;
static lv_obj_t *hs_clock_a_box;
static lv_obj_t *hs_clock_a_time_shadow;
static lv_obj_t *hs_clock_a_time;
static lv_obj_t *hs_clock_a_date;
static lv_obj_t *hs_clock_a_lunar;
static lv_obj_t *hs_clock_b_box;
static lv_obj_t *hs_clock_b_hour;
static lv_obj_t *hs_clock_b_min;
static lv_obj_t *hs_clock_b_date;
static lv_obj_t *hs_clock_b_lunar;
static lv_obj_t *hs_clock_c_box;
static lv_obj_t *hs_clock_c_img;
static lv_obj_t *hs_clock_c_pill;
static lv_obj_t *hs_clock_c_label;
static lv_obj_t *hs_custom_box;
static lv_obj_t *hs_custom_label;
static lv_obj_t *hs_np_pill;
static lv_obj_t *hs_np_art_box;
static lv_obj_t *hs_np_art_img;
static lv_obj_t *hs_np_art_note;
static lv_obj_t *hs_np_cd_dot;
static lv_obj_t *hs_np_play_btn;
static lv_obj_t *hs_np_icon;
static lv_obj_t *hs_np_title;
static lv_obj_t *hs_np_artist;

// Analog clock ARGB8888 canvas buffer (no LV_USE_LINE required)
#define ANALOG_SZ 124
static lv_color32_t analog_pixels[ANALOG_SZ * ANALOG_SZ];
static lv_image_dsc_t analog_dsc;
static int last_clock_key = -1;

// Home screen settings widgets
static lv_obj_t *set_enable_sw;
static lv_obj_t *set_wake_row, *set_wake_sw;
static lv_obj_t *set_dtap_sleep_row, *set_dtap_sleep_sw;
static lv_obj_t *set_mode_card;
static lv_obj_t *set_mode_pills[HS_MODE_COUNT];
static lv_obj_t *set_album_card;
static lv_obj_t *set_album_fill_pill, *set_album_framed_pill, *set_album_player_pill;
static lv_obj_t *set_viz_card, *set_viz_layers_group;
static lv_obj_t *set_viz_full_row, *set_viz_full_sw;
static const char *const hs_viz_styles[] = {
	[SCREENSAVER_VIZ_STYLE_NEON] = "screensaver_viz_neon",
	[SCREENSAVER_VIZ_STYLE_LED] = "screensaver_viz_led",
	[SCREENSAVER_VIZ_STYLE_FILAMENTS] = "screensaver_viz_filaments",
	[SCREENSAVER_VIZ_STYLE_PULSE_LINES] = "screensaver_viz_pulse_lines",
	[SCREENSAVER_VIZ_STYLE_TAPE_DECK] = "screensaver_viz_tape_deck",
	[SCREENSAVER_VIZ_STYLE_VU_METER] = "screensaver_viz_vumeter",
};
static lv_obj_t *set_viz_style_pills[sizeof(hs_viz_styles) / sizeof(hs_viz_styles[0])];
static const struct {
	const char *label;
	filaments_layer_t layer;
} hs_viz_layers[] = {
	{"screensaver_viz_sharp", FILAMENTS_SHARP},
	{"screensaver_viz_soft", FILAMENTS_SOFT},
	{"screensaver_viz_sparks", FILAMENTS_SPARKS},
	{"screensaver_viz_tunnel", FILAMENTS_TUNNEL},
};
static lv_obj_t *set_viz_layer_pills[sizeof(hs_viz_layers) / sizeof(hs_viz_layers[0])];
static lv_obj_t *set_clock_widget_row, *set_clock_widget_sw;
static lv_obj_t *set_clock_style_card;
static lv_obj_t *set_clock_pills[HS_CLOCK_COUNT];
static lv_obj_t *set_clock_pos_card;
static lv_obj_t *set_clock_pos_pills[HS_POS_COUNT];
static lv_obj_t *set_clock_align_card;
static lv_obj_t *set_clock_align_pills[HS_HALIGN_COUNT];
static lv_obj_t *set_clock_size_card;
static lv_obj_t *set_clock_size_pills[HS_SIZE_COUNT];
static lv_obj_t *set_clock_bg_card;
static lv_obj_t *set_clock_bg_pills[HS_CBG_COUNT];
static lv_obj_t *set_seconds_row, *set_seconds_sw;
static lv_obj_t *set_custom_row, *set_custom_val;
static lv_obj_t *hs_text_modal;
static lv_obj_t *hs_text_ta;
static keyboard_t *hs_text_kb;
static lv_obj_t *set_clock_font_card;
static lv_obj_t *set_clock_font_row;
static lv_obj_t *set_wallpaper_row;
static lv_obj_t *set_np_row, *set_np_sw;
static lv_obj_t *set_swipe_card;
static lv_obj_t *set_swipe_pills[HS_PLAYER_SWIPE_COUNT];
static lv_obj_t *set_rand_bg_row, *set_rand_bg_sw;

// Swipe gesture & live directional slide animation state
enum {
	HS_DRAG_NONE = 0,
	HS_DRAG_UP = 1,
	HS_DRAG_LEFT = 2,
	HS_DRAG_DOWN = 3,
	HS_DRAG_RIGHT = 4,
};

#define HS_DRAG_ENGAGE_PX 12
#define HS_SLIDE_ANIM_MS 220

static bool hs_tracking;
static lv_point_t hs_swipe_start;
static bool hs_swipe_consumed;
static int hs_drag_mode = HS_DRAG_NONE;
static lv_obj_t *hs_slide_panel;
static lv_draw_buf_t *hs_menu_snap;
static bool hs_slide_anim_running;
static lv_obj_t *hs_slide_target_screen;

// Wake-lock overlay drag/dismiss state
static bool hs_lock_tracking;
static lv_point_t hs_lock_start;
static int hs_lock_drag_mode = HS_DRAG_NONE;
static bool hs_lock_anim_running;
static bool hs_lock_dismissing;
static bool hs_lock_open_player;

// Double-tap empty space on Home/Lock screen to sleep
static bool hs_last_tap_valid;
static uint32_t hs_last_tap_ms;
static lv_point_t hs_last_tap_pt;

static void hs_reset_double_tap(void) {
	hs_last_tap_valid = false;
}

static bool hs_point_in_obj_pad(lv_obj_t *obj, lv_point_t pt, int pad) {
	if (!obj || lv_obj_is_hidden(obj)) return false;
	lv_area_t a;
	lv_obj_get_coords(obj, &a);
	return pt.x >= a.x1 - pad && pt.x <= a.x2 + pad && pt.y >= a.y1 - pad && pt.y <= a.y2 + pad;
}

static void hs_handle_empty_tap(lv_event_t *e, lv_point_t start_pt, lv_point_t end_pt) {
	if (!hs_double_tap_sleep || !power_screen_is_on()) {
		hs_reset_double_tap();
		return;
	}
	if (LV_ABS(end_pt.x - start_pt.x) > HS_DTAP_TAP_SLOP_PX ||
		LV_ABS(end_pt.y - start_pt.y) > HS_DTAP_TAP_SLOP_PX) {
		hs_reset_double_tap();
		return;
	}
	lv_obj_t *orig = lv_event_get_target_obj(e);
	if ((orig != homescreen_screen && orig != hs_lock_overlay && orig != hs_content) ||
		hs_point_in_obj_pad(hs_np_pill, start_pt, 8) ||
		hs_point_in_obj_pad(hs_np_pill, end_pt, 8)) {
		hs_reset_double_tap();
		return;
	}
	if (hs_last_tap_valid && lv_tick_elaps(hs_last_tap_ms) <= HS_DTAP_MAX_MS &&
		LV_ABS(end_pt.x - hs_last_tap_pt.x) <= HS_DTAP_MAX_DIST_PX &&
		LV_ABS(end_pt.y - hs_last_tap_pt.y) <= HS_DTAP_MAX_DIST_PX) {
		hs_reset_double_tap();
		power_screen_off();
		return;
	}
	hs_last_tap_valid = true;
	hs_last_tap_ms = lv_tick_get();
	hs_last_tap_pt = end_pt;
}

static bool hs_lock_is_visible(void) {
	return hs_lock_overlay && !lv_obj_is_hidden(hs_lock_overlay);
}

static void hs_sync_display_mode(bool active, bool screen_on);
static void hs_lock_finish_dismiss(void);

static int clamp_int(int v, int lo, int hi) {
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}

static void hs_load_config(void) {
	hs_enabled = config_get_bool("homescreen", "enabled", true);
	hs_wake_lock = config_get_bool("homescreen", "wake_lock", true);
	hs_double_tap_sleep = config_get_bool("homescreen", "double_tap_sleep", true);
	hs_mode = clamp_int((int)config_get_int("homescreen", "mode", HS_MODE_WALLPAPER), 0, HS_MODE_COUNT - 1);
	hs_clock_widget = config_get_bool("homescreen", "clock_widget", true);
	hs_clock_style = clamp_int((int)config_get_int("homescreen", "clock_style", HS_CLOCK_A), 0, HS_CLOCK_COUNT - 1);
	hs_clock_pos = clamp_int((int)config_get_int("homescreen", "clock_pos", HS_POS_TOP), 0, HS_POS_COUNT - 1);
	hs_clock_align = clamp_int((int)config_get_int("homescreen", "clock_align", HS_HALIGN_CENTER), 0, HS_HALIGN_COUNT - 1);
	hs_clock_size = clamp_int((int)config_get_int("homescreen", "clock_size", HS_SIZE_MEDIUM), 0, HS_SIZE_COUNT - 1);
	hs_clock_bg = clamp_int((int)config_get_int("homescreen", "clock_bg", HS_CBG_GLASS), 0, HS_CBG_COUNT - 1);
	hs_show_seconds = config_get_bool("homescreen", "show_seconds", false);
	const char *ct = config_get("homescreen", "custom_text", "");
	snprintf(hs_custom_text, sizeof(hs_custom_text), "%s", ct ? ct : "");
	hs_mini_player_on = config_get_bool("homescreen", "mini_player", true);
	hs_player_swipe_dir = clamp_int((int)config_get_int("homescreen", "player_swipe_dir", HS_PLAYER_SWIPE_DOWN), 0, HS_PLAYER_SWIPE_COUNT - 1);
}

static void hs_save_config(void) {
	config_set_bool("homescreen", "enabled", hs_enabled);
	config_set_bool("homescreen", "wake_lock", hs_wake_lock);
	config_set_bool("homescreen", "double_tap_sleep", hs_double_tap_sleep);
	config_set_int("homescreen", "mode", hs_mode);
	config_set_bool("homescreen", "clock_widget", hs_clock_widget);
	config_set_int("homescreen", "clock_style", hs_clock_style);
	config_set_int("homescreen", "clock_pos", hs_clock_pos);
	config_set_int("homescreen", "clock_align", hs_clock_align);
	config_set_int("homescreen", "clock_size", hs_clock_size);
	config_set_int("homescreen", "clock_bg", hs_clock_bg);
	config_set_bool("homescreen", "show_seconds", hs_show_seconds);
	config_set("homescreen", "custom_text", hs_custom_text);
	config_set_bool("homescreen", "mini_player", hs_mini_player_on);
	config_set_int("homescreen", "player_swipe_dir", hs_player_swipe_dir);
	config_save();
}

bool homescreen_enabled(void) {
	return hs_enabled;
}

static void hs_refresh_settings_summary(void);

int homescreen_player_swipe_dir(void) {
	return hs_player_swipe_dir;
}

void homescreen_set_player_swipe_dir(int dir) {
	hs_player_swipe_dir = clamp_int(dir, 0, HS_PLAYER_SWIPE_COUNT - 1);
	hs_save_config();
	hs_refresh_settings_summary();
}

static void hs_apply_clock_layout(void) {
	if (!hs_clock_a_box || !hs_clock_b_box || !hs_clock_c_box) return;

	lv_align_t align = LV_ALIGN_TOP_MID;
	int x_off = 0;
	int y_off = 46;
	lv_flex_align_t cross = LV_FLEX_ALIGN_CENTER;
	lv_text_align_t talign = LV_TEXT_ALIGN_CENTER;
	if (hs_clock_pos == HS_POS_CENTER) {
		y_off = -12;
		if (hs_clock_align == HS_HALIGN_LEFT) { align = LV_ALIGN_LEFT_MID; x_off = 14; cross = LV_FLEX_ALIGN_START; talign = LV_TEXT_ALIGN_LEFT; }
		else if (hs_clock_align == HS_HALIGN_RIGHT) { align = LV_ALIGN_RIGHT_MID; x_off = -14; cross = LV_FLEX_ALIGN_END; talign = LV_TEXT_ALIGN_RIGHT; }
		else { align = LV_ALIGN_CENTER; }
	} else if (hs_clock_pos == HS_POS_BOTTOM) {
		y_off = (hs_np_pill && !lv_obj_is_hidden(hs_np_pill)) ? -92 : -28;
		if (hs_clock_align == HS_HALIGN_LEFT) { align = LV_ALIGN_BOTTOM_LEFT; x_off = 14; cross = LV_FLEX_ALIGN_START; talign = LV_TEXT_ALIGN_LEFT; }
		else if (hs_clock_align == HS_HALIGN_RIGHT) { align = LV_ALIGN_BOTTOM_RIGHT; x_off = -14; cross = LV_FLEX_ALIGN_END; talign = LV_TEXT_ALIGN_RIGHT; }
		else { align = LV_ALIGN_BOTTOM_MID; }
	} else {
		if (hs_clock_align == HS_HALIGN_LEFT) { align = LV_ALIGN_TOP_LEFT; x_off = 14; cross = LV_FLEX_ALIGN_START; talign = LV_TEXT_ALIGN_LEFT; }
		else if (hs_clock_align == HS_HALIGN_RIGHT) { align = LV_ALIGN_TOP_RIGHT; x_off = -14; cross = LV_FLEX_ALIGN_END; talign = LV_TEXT_ALIGN_RIGHT; }
		else { align = LV_ALIGN_TOP_MID; }
	}
	lv_obj_set_flex_align(hs_clock_a_box, LV_FLEX_ALIGN_CENTER, cross, cross);
	lv_obj_set_flex_align(hs_clock_b_box, LV_FLEX_ALIGN_CENTER, cross, cross);
	lv_obj_set_flex_align(hs_clock_c_box, LV_FLEX_ALIGN_CENTER, cross, cross);
	lv_obj_align(hs_clock_a_box, align, x_off, y_off);
	lv_obj_align(hs_clock_b_box, align, x_off, y_off);
	lv_obj_align(hs_clock_c_box, align, x_off, y_off);
	if (hs_clock_a_date) lv_obj_set_style_text_align(hs_clock_a_date, talign, 0);
	if (hs_clock_b_date) lv_obj_set_style_text_align(hs_clock_b_date, talign, 0);
	if (hs_clock_a_lunar) lv_obj_set_style_text_align(hs_clock_a_lunar, talign, 0);
	if (hs_clock_b_lunar) lv_obj_set_style_text_align(hs_clock_b_lunar, talign, 0);
	if (hs_custom_box && hs_custom_label) {
		bool show_ct = hs_custom_text[0] != '\0' && !hs_media_active;
		lv_obj_set_hidden(hs_custom_box, !show_ct);
		lv_label_set_text(hs_custom_label, hs_custom_text);
		lv_obj_set_style_text_align(hs_custom_label, talign, 0);
		lv_align_t c_align = LV_ALIGN_BOTTOM_MID;
		int cy = (hs_np_pill && !lv_obj_is_hidden(hs_np_pill)) ? -88 : -24;
		if (hs_clock_pos == HS_POS_BOTTOM) {
			c_align = (hs_clock_align == HS_HALIGN_LEFT) ? LV_ALIGN_TOP_LEFT :
					  (hs_clock_align == HS_HALIGN_RIGHT) ? LV_ALIGN_TOP_RIGHT : LV_ALIGN_TOP_MID;
			cy = 48;
		} else {
			c_align = (hs_clock_align == HS_HALIGN_LEFT) ? LV_ALIGN_BOTTOM_LEFT :
					  (hs_clock_align == HS_HALIGN_RIGHT) ? LV_ALIGN_BOTTOM_RIGHT : LV_ALIGN_BOTTOM_MID;
		}
		lv_obj_align(hs_custom_box, c_align, x_off, cy);
	}

	lv_color_t bg_col = lv_color_make(12, 16, 28);
	lv_opa_t bg_opa = LV_OPA_50;
	lv_color_t bd_col = lv_color_white();
	lv_opa_t bd_opa = LV_OPA_30;
	int bd_w = 1;
	if (hs_clock_bg == HS_CBG_SOLID) {
		bg_col = lv_color_make(8, 10, 14);
		bg_opa = LV_OPA_COVER;
		bd_col = lv_color_make(48, 52, 64);
		bd_opa = LV_OPA_COVER;
	} else if (hs_clock_bg == HS_CBG_CLEAR) {
		bg_opa = LV_OPA_TRANSP;
		bd_w = 0;
	} else if (hs_clock_bg == HS_CBG_ACCENT) {
		bg_col = lv_color_mix(theme()->accent, lv_color_make(10, 12, 18), 115);
		bg_opa = LV_OPA_70;
		bd_col = theme()->accent;
		bd_opa = LV_OPA_60;
	}

	lv_obj_t *cards[3] = {hs_clock_a_box, hs_clock_b_box, hs_clock_c_pill};
	for (int i = 0; i < 3; i++) {
		if (!cards[i]) continue;
		lv_obj_set_style_bg_color(cards[i], bg_col, 0);
		lv_obj_set_style_bg_opa(cards[i], bg_opa, 0);
		lv_obj_set_style_border_width(cards[i], bd_w, 0);
		lv_obj_set_style_border_color(cards[i], bd_col, 0);
		lv_obj_set_style_border_opa(cards[i], bd_opa, 0);
	}
	if (hs_clock_a_time_shadow) {
		lv_obj_set_style_text_opa(hs_clock_a_time_shadow,
								  hs_clock_bg == HS_CBG_CLEAR ? LV_OPA_COVER : LV_OPA_60, 0);
	}
}

static void hs_apply_wallpaper_to_ui(void) {
	if (!hs_bg_img) {
		return;
	}
	if (hs_mode == HS_MODE_BLACK) {
		lv_obj_set_hidden(hs_bg_img, true);
		if (hs_scrim) lv_obj_set_hidden(hs_scrim, true);
		if (hs_top_strip) lv_obj_set_hidden(hs_top_strip, true);
		if (hs_content) lv_obj_set_style_bg_color(hs_content, lv_color_black(), 0);
		if (homescreen_screen) lv_obj_set_style_bg_color(homescreen_screen, lv_color_black(), 0);
		hs_apply_clock_layout();
		return;
	}
	lv_obj_set_hidden(hs_bg_img, false);
	if (hs_scrim) lv_obj_set_hidden(hs_scrim, false);
	if (hs_top_strip) lv_obj_set_hidden(hs_top_strip, false);
	if (hs_content) lv_obj_set_style_bg_color(hs_content, lv_color_make(9, 11, 16), 0);
	if (homescreen_screen) lv_obj_set_style_bg_color(homescreen_screen, lv_color_make(9, 11, 16), 0);

	const lv_image_dsc_t *src = glassbg_source();
	if (!src || src->header.w == 0 || src->header.h == 0) {
		hs_apply_clock_layout();
		return;
	}
	lv_image_set_src(hs_bg_img, src);
	lv_image_set_scale(hs_bg_img, LV_SCALE_NONE);
	lv_image_set_inner_align(hs_bg_img, LV_IMAGE_ALIGN_COVER);
	lv_obj_invalidate(hs_bg_img);
	hs_apply_clock_layout();
}

// ---------------------------------------------------------------------------
// Analog clock (Kiểu C) software renderer into ARGB8888 (no LV_USE_LINE needed)
// ---------------------------------------------------------------------------

static const int16_t SIN60[60] = {
	0,    107,  213,  316,  416,  512,  602,  685,  761,  828,
	887,  935,  974,  1002, 1018, 1024, 1018, 1002, 974,  935,
	887,  828,  761,  685,  602,  512,  416,  316,  213,  107,
	0,    -107, -213, -316, -416, -512, -602, -685, -761, -828,
	-887, -935, -974, -1002,-1018,-1024,-1018,-1002,-974, -935,
	-887, -828, -761, -685, -602, -512, -416, -316, -213, -107,
};

static inline void blend_px(lv_color32_t *dst, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
	if (a == 0) return;
	if (a == 255 || dst->alpha == 0) {
		dst->red = r;
		dst->green = g;
		dst->blue = b;
		dst->alpha = a;
		return;
	}
	uint32_t out_a = (uint32_t)a + ((uint32_t)dst->alpha * (255u - a)) / 255u;
	if (out_a == 0) return;
	dst->red = (uint8_t)(((uint32_t)r * a + (uint32_t)dst->red * dst->alpha * (255u - a) / 255u) / out_a);
	dst->green = (uint8_t)(((uint32_t)g * a + (uint32_t)dst->green * dst->alpha * (255u - a) / 255u) / out_a);
	dst->blue = (uint8_t)(((uint32_t)b * a + (uint32_t)dst->blue * dst->alpha * (255u - a) / 255u) / out_a);
	dst->alpha = (uint8_t)out_a;
}

static void draw_capsule(float x0, float y0, float x1, float y1, float half_w,
						 uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
	float dx = x1 - x0;
	float dy = y1 - y0;
	float len2 = dx * dx + dy * dy;
	int min_x = clamp_int((int)((x0 < x1 ? x0 : x1) - half_w - 2), 0, ANALOG_SZ - 1);
	int max_x = clamp_int((int)((x0 > x1 ? x0 : x1) + half_w + 2), 0, ANALOG_SZ - 1);
	int min_y = clamp_int((int)((y0 < y1 ? y0 : y1) - half_w - 2), 0, ANALOG_SZ - 1);
	int max_y = clamp_int((int)((y0 > y1 ? y0 : y1) + half_w + 2), 0, ANALOG_SZ - 1);
	float outer = half_w + 0.8f;
	float outer2 = outer * outer;

	for (int py = min_y; py <= max_y; py++) {
		for (int px = min_x; px <= max_x; px++) {
			float fx = (float)px + 0.5f - x0;
			float fy = (float)py + 0.5f - y0;
			float t = (len2 > 0.001f) ? (fx * dx + fy * dy) / len2 : 0.0f;
			if (t < 0.0f) t = 0.0f;
			if (t > 1.0f) t = 1.0f;
			float cx = fx - dx * t;
			float cy = fy - dy * t;
			float d2 = cx * cx + cy * cy;
			if (d2 >= outer2) continue;
			float cov = 1.0f;
			if (d2 > half_w * half_w) {
				uint32_t d_q8 = utils_isqrt32((uint32_t)(d2 * 65536.0f));
				float d = (float)d_q8 / 256.0f;
				cov = (outer - d) / 0.8f;
				if (cov < 0.0f) cov = 0.0f;
				if (cov > 1.0f) cov = 1.0f;
			}
			blend_px(&analog_pixels[py * ANALOG_SZ + px], r, g, b, (uint8_t)((float)a * cov));
		}
	}
}

static void render_analog_dial(int hour, int minute, int second) {
	const float c = (float)ANALOG_SZ * 0.5f;
	const float r_bg = 59.0f;
	const float r_rim = 60.5f;

	for (int y = 0; y < ANALOG_SZ; y++) {
		for (int x = 0; x < ANALOG_SZ; x++) {
			float fx = (float)x + 0.5f - c;
			float fy = (float)y + 0.5f - c;
			float d2 = fx * fx + fy * fy;
			lv_color32_t px = {0, 0, 0, 0};
			if (d2 <= r_rim * r_rim) {
				if (d2 <= (r_bg - 1.5f) * (r_bg - 1.5f)) {
					px.red = 12; px.green = 16; px.blue = 28; px.alpha = 132;
				} else {
					px.red = 255; px.green = 255; px.blue = 255; px.alpha = 86;
				}
			}
			analog_pixels[y * ANALOG_SZ + x] = px;
		}
	}

	for (int i = 0; i < 12; i++) {
		int idx = (i * 5) % 60;
		float sx = (float)SIN60[idx] / 1024.0f;
		float sy = -(float)SIN60[(idx + 15) % 60] / 1024.0f;
		bool major = (i % 3 == 0);
		float r0 = major ? 45.0f : 49.0f;
		float r1 = 54.0f;
		draw_capsule(c + sx * r0, c + sy * r0, c + sx * r1, c + sy * r1,
					 major ? 1.3f : 0.8f, 255, 255, 255, major ? 235 : 130);
	}

	int h_idx = ((hour % 12) * 5 + minute / 12) % 60;
	float hsx = (float)SIN60[h_idx] / 1024.0f;
	float hsy = -(float)SIN60[(h_idx + 15) % 60] / 1024.0f;
	draw_capsule(c, c, c + hsx * 30.0f, c + hsy * 30.0f, 2.2f, 255, 255, 255, 255);

	int m_idx = minute % 60;
	float msx = (float)SIN60[m_idx] / 1024.0f;
	float msy = -(float)SIN60[(m_idx + 15) % 60] / 1024.0f;
	draw_capsule(c, c, c + msx * 42.0f, c + msy * 42.0f, 1.4f, 255, 255, 255, 240);

	int s_idx = second % 60;
	float ssx = (float)SIN60[s_idx] / 1024.0f;
	float ssy = -(float)SIN60[(s_idx + 15) % 60] / 1024.0f;
	draw_capsule(c - ssx * 8.0f, c - ssy * 8.0f, c + ssx * 46.0f, c + ssy * 46.0f, 0.8f, 255, 255, 255, 185);

	draw_capsule(c, c, c, c, 3.2f, 255, 255, 255, 255);

	if (hs_clock_c_img) {
		lv_obj_invalidate(hs_clock_c_img);
	}
}

// ---------------------------------------------------------------------------
// Home screen clock & Now Playing refresh
// ---------------------------------------------------------------------------

static void format_date_str(const struct tm *tm_now, char *out, size_t out_sz) {
	static const char *const DAY_KEYS[7] = {
		"homescreen_day_sun", "homescreen_day_mon", "homescreen_day_tue",
		"homescreen_day_wed", "homescreen_day_thu", "homescreen_day_fri",
		"homescreen_day_sat",
	};
	int wday = (tm_now->tm_wday >= 0 && tm_now->tm_wday < 7) ? tm_now->tm_wday : 0;
	snprintf(out, out_sz, "%s, %02d/%02d/%04d", tr(DAY_KEYS[wday]), tm_now->tm_mday, tm_now->tm_mon + 1,
			 tm_now->tm_year + 1900);
}

static void hs_apply_clock_visibility(void) {
	if (!hs_clock_a_box) return;
	bool show = hs_clock_widget && !hs_media_active;
	lv_obj_set_hidden(hs_clock_a_box, !show || hs_clock_style != HS_CLOCK_A);
	lv_obj_set_hidden(hs_clock_b_box, !show || hs_clock_style != HS_CLOCK_B);
	lv_obj_set_hidden(hs_clock_c_box, !show || hs_clock_style != HS_CLOCK_C);
	if (hs_custom_box) {
		lv_obj_set_hidden(hs_custom_box, hs_custom_text[0] == '\0' || hs_media_active);
	}
}

static void hs_update_clock(bool force) {
	time_t now = time(NULL);
	struct tm local;
	localtime_r(&now, &local);

	int key = (hs_clock_style == HS_CLOCK_C || hs_show_seconds)
				  ? (local.tm_hour * 3600 + local.tm_min * 60 + local.tm_sec)
				  : (local.tm_hour * 60 + local.tm_min);
	if (!force && key == last_clock_key) {
		return;
	}
	last_clock_key = key;

	char hm[24];
	clock_format_hm(hm, sizeof(hm), local.tm_hour, local.tm_min);
	if (hs_show_seconds) {
		char sec_suf[8];
		snprintf(sec_suf, sizeof(sec_suf), ":%02d", local.tm_sec);
		size_t l = strlen(hm);
		if (l + strlen(sec_suf) < sizeof(hm)) {
			memcpy(hm + l, sec_suf, strlen(sec_suf) + 1);
		}
	}
	char date_buf[48];
	format_date_str(&local, date_buf, sizeof(date_buf));

	bool subline_on = hs_plugin_subline_text[0] != '\0';
	lv_color_t subline_col = hs_plugin_subline_rgb ? lv_color_hex(hs_plugin_subline_rgb) : lv_color_make(200, 220, 255);

	int disp_h = local.tm_hour;
	if (!clock_use_24h()) {
		disp_h = disp_h % 12;
		if (disp_h == 0) disp_h = 12;
	}
	char hh[8], mm[16];
	snprintf(hh, sizeof(hh), "%02d", disp_h);
	if (hs_show_seconds) {
		snprintf(mm, sizeof(mm), "%02d:%02d", local.tm_min, local.tm_sec);
	} else {
		snprintf(mm, sizeof(mm), "%02d", local.tm_min);
	}

	if (hs_clock_a_time_shadow) lv_label_set_text(hs_clock_a_time_shadow, hm);
	if (hs_clock_a_time) lv_label_set_text(hs_clock_a_time, hm);
	if (hs_clock_a_date) lv_label_set_text(hs_clock_a_date, date_buf);
	if (hs_clock_a_lunar) {
		lv_label_set_text(hs_clock_a_lunar, hs_plugin_subline_text);
		lv_obj_set_style_text_color(hs_clock_a_lunar, subline_col, 0);
		lv_obj_set_hidden(hs_clock_a_lunar, !subline_on);
	}
	if (hs_clock_b_hour) lv_label_set_text(hs_clock_b_hour, hh);
	if (hs_clock_b_min) lv_label_set_text(hs_clock_b_min, mm);
	if (hs_clock_b_date) lv_label_set_text(hs_clock_b_date, date_buf);
	if (hs_clock_b_lunar) {
		lv_label_set_text(hs_clock_b_lunar, hs_plugin_subline_text);
		lv_obj_set_style_text_color(hs_clock_b_lunar, subline_col, 0);
		lv_obj_set_hidden(hs_clock_b_lunar, !subline_on);
	}
	if (hs_clock_c_label) {
		char combo[192];
		if (subline_on) {
			snprintf(combo, sizeof(combo), "%s \xC2\xB7 %s\n%s", hm, date_buf, hs_plugin_subline_text);
		} else {
			snprintf(combo, sizeof(combo), "%s \xC2\xB7 %s", hm, date_buf);
		}
		lv_label_set_text(hs_clock_c_label, combo);
	}
	if (hs_clock_widget && hs_clock_style == HS_CLOCK_C) {
		render_analog_dial(local.tm_hour, local.tm_min, local.tm_sec);
	}
}

static void hs_apply_np_player_style(void) {
	if (!hs_np_pill) return;
	player_layout_t pl = player_layout_get();
	bool aura_light = (pl == PLAYER_LAYOUT_AURA) && config_get_bool("screen", "player_aura_light", false);
	lv_color_t bg = lv_color_make(16, 20, 34);
	lv_opa_t bg_opa = LV_OPA_70;
	lv_color_t bd = lv_color_white();
	lv_opa_t bd_opa = LV_OPA_20;
	int bd_w = 1;
	int card_rad = 14;
	int art_rad = 8;
	int art_bd_w = 0;
	lv_color_t art_bd = lv_color_white();
	lv_color_t title_col = lv_color_white();
	lv_color_t artist_col = lv_color_make(200, 210, 230);
	lv_color_t play_bg = theme()->accent;
	lv_opa_t play_opa = LV_OPA_TRANSP;
	lv_color_t play_fg = theme()->accent;
	bool show_cd_dot = false;

	if (pl == PLAYER_LAYOUT_STICKER) {
		bg = lv_color_hex(0x100d18);
		bg_opa = LV_OPA_90;
		bd = lv_color_hex(0xff2b93);
		bd_opa = LV_OPA_COVER;
		bd_w = 2;
		card_rad = 12;
		art_rad = 6;
		art_bd_w = 2;
		art_bd = lv_color_hex(0xff2b93);
		play_bg = lv_color_hex(0xffe600);
		play_opa = LV_OPA_COVER;
		play_fg = lv_color_hex(0x111118);
	} else if (pl == PLAYER_LAYOUT_AURA) {
		card_rad = LV_RADIUS_CIRCLE;
		art_rad = LV_RADIUS_CIRCLE;
		play_bg = theme()->accent;
		play_opa = LV_OPA_COVER;
		play_fg = lv_color_white();
		if (aura_light) {
			bg = lv_color_hex(0xf8fafc);
			bg_opa = LV_OPA_90;
			bd = lv_color_hex(0xcbd5e1);
			bd_opa = LV_OPA_80;
			title_col = lv_color_hex(0x111827);
			artist_col = lv_color_hex(0x64748b);
		} else {
			bg = lv_color_hex(0x121620);
			bg_opa = LV_OPA_80;
			bd = theme()->accent;
			bd_opa = LV_OPA_60;
		}
	} else if (pl == PLAYER_LAYOUT_HALO) {
		bg = lv_color_hex(0x0b0e14);
		bg_opa = LV_OPA_90;
		bd = theme()->accent;
		bd_opa = LV_OPA_70;
		card_rad = LV_RADIUS_CIRCLE;
		art_rad = LV_RADIUS_CIRCLE;
		art_bd_w = 2;
		art_bd = theme()->accent;
		play_fg = theme()->accent;
	} else if (pl == PLAYER_LAYOUT_CDWAVE) {
		bg = lv_color_hex(0x11141c);
		bg_opa = LV_OPA_80;
		bd = theme()->accent;
		bd_opa = LV_OPA_50;
		card_rad = LV_RADIUS_CIRCLE;
		art_rad = LV_RADIUS_CIRCLE;
		art_bd_w = 1;
		art_bd = theme()->accent;
		play_fg = theme()->accent;
		show_cd_dot = true;
	} else if (pl == PLAYER_LAYOUT_PUNCH) {
		bg = lv_color_hex(0x090a0d);
		bg_opa = LV_OPA_90;
		bd = lv_color_hex(0x2a303c);
		bd_opa = LV_OPA_COVER;
		card_rad = 10;
		art_rad = 8;
		artist_col = lv_color_hex(0xa8b0bc);
		play_fg = theme()->accent;
	} else if (pl == PLAYER_LAYOUT_VINYL) {
		bg = lv_color_hex(0x14161c);
		bg_opa = LV_OPA_80;
		bd = lv_color_hex(0x3a4050);
		bd_opa = LV_OPA_80;
		card_rad = 10;
		art_rad = LV_RADIUS_CIRCLE;
		art_bd_w = 2;
		art_bd = lv_color_hex(0x2d323e);
		play_fg = lv_color_white();
	} else if (pl == PLAYER_LAYOUT_GALLERY || pl == PLAYER_LAYOUT_IMMERSIVE ||
			   pl == PLAYER_LAYOUT_POSTER || pl == PLAYER_LAYOUT_ALBUM_ART_MAX) {
		bg = lv_color_hex(0x10131a);
		bg_opa = LV_OPA_70;
		bd = lv_color_white();
		bd_opa = LV_OPA_30;
		card_rad = 10;
		art_rad = 8;
		play_fg = lv_color_white();
	} else {
		bg = theme()->panel;
		bg_opa = LV_OPA_80;
		bd = theme()->text_secondary;
		bd_opa = LV_OPA_30;
		title_col = theme()->text_primary;
		artist_col = theme()->text_secondary;
		play_fg = theme()->accent;
	}

	lv_obj_set_style_bg_color(hs_np_pill, bg, 0);
	lv_obj_set_style_bg_opa(hs_np_pill, bg_opa, 0);
	lv_obj_set_style_radius(hs_np_pill, card_rad, 0);
	lv_obj_set_style_border_width(hs_np_pill, bd_w, 0);
	lv_obj_set_style_border_color(hs_np_pill, bd, 0);
	lv_obj_set_style_border_opa(hs_np_pill, bd_opa, 0);

	if (hs_np_art_box) {
		lv_obj_set_style_radius(hs_np_art_box, art_rad, 0);
		lv_obj_set_style_border_width(hs_np_art_box, art_bd_w, 0);
		lv_obj_set_style_border_color(hs_np_art_box, art_bd, 0);
		lv_obj_set_style_border_opa(hs_np_art_box, LV_OPA_COVER, 0);
	}
	if (hs_np_art_img) {
		lv_obj_set_style_radius(hs_np_art_img, art_rad, 0);
	}
	if (hs_np_cd_dot) {
		lv_obj_set_hidden(hs_np_cd_dot, !show_cd_dot);
	}
	if (hs_np_title) lv_obj_set_style_text_color(hs_np_title, title_col, 0);
	if (hs_np_artist) lv_obj_set_style_text_color(hs_np_artist, artist_col, 0);
	if (hs_np_play_btn) {
		lv_obj_set_style_bg_color(hs_np_play_btn, play_bg, 0);
		lv_obj_set_style_bg_opa(hs_np_play_btn, play_opa, 0);
	}
	if (hs_np_icon) {
		lv_obj_set_style_image_recolor(hs_np_icon, play_fg, 0);
		lv_obj_set_style_image_recolor_opa(hs_np_icon, LV_OPA_COVER, 0);
	}
}

void homescreen_notify_cover_release(void) {
	if (hs_np_art_img) {
		lv_image_set_src(hs_np_art_img, NULL);
		lv_obj_set_hidden(hs_np_art_img, true);
	}
	if (hs_np_art_note) {
		lv_obj_set_hidden(hs_np_art_note, false);
	}
}

void homescreen_notify_player_layout(void) {
	hs_apply_np_player_style();
	if (hs_media_active) {
		screensaver_notify_player_layout();
	}
}

static void hs_np_play_cb(lv_event_t *e) {
	(void)e;
	hs_reset_double_tap();
	if (hs_swipe_consumed) {
		hs_swipe_consumed = false;
		return;
	}
	device_state_toggle_play_pause();
	device_state_t st;
	device_state_get(&st);
	if (hs_np_icon) {
		lv_image_set_src(hs_np_icon, st.status == AUDIO_STATUS_PLAYING ? &icon_pause : &icon_play);
	}
}

static void hs_update_now_playing(void) {
	if (!hs_np_pill) return;
	hs_apply_np_player_style();
	if (hs_media_active || !hs_mini_player_on) {
		lv_obj_set_hidden(hs_np_pill, true);
		return;
	}
	device_state_t st;
	device_state_get(&st);
	bool loaded = (st.current_file[0] != '\0' || st.live) && st.status != AUDIO_STATUS_STOPPED;
	if (!loaded) {
		lv_obj_set_hidden(hs_np_pill, true);
		return;
	}
	const char *title = st.metadata.title[0] ? st.metadata.title : (st.live ? tr("player_live") : st.current_file);
	if (!st.metadata.title[0] && !st.live) {
		const char *slash = strrchr(st.current_file, '/');
		if (slash) title = slash + 1;
	}
	const char *artist = st.metadata.artist[0] ? st.metadata.artist : "";
	scrolltext_set(hs_np_title, title);
	scrolltext_set(hs_np_artist, artist);
	lv_obj_set_hidden(hs_np_artist, artist[0] == '\0');
	lv_image_set_src(hs_np_icon, st.status == AUDIO_STATUS_PLAYING ? &icon_pause : &icon_play);

	const lv_image_dsc_t *cov = player_cover_image();
	if (hs_np_art_img && hs_np_art_note) {
		if (cov && cov->data && cov->header.w > 0 && cov->header.h > 0) {
			lv_image_set_src(hs_np_art_img, cov);
			lv_obj_set_hidden(hs_np_art_img, false);
			lv_obj_set_hidden(hs_np_art_note, true);
		} else {
			lv_image_set_src(hs_np_art_img, NULL);
			lv_obj_set_hidden(hs_np_art_img, true);
			lv_obj_set_hidden(hs_np_art_note, false);
		}
	}
	lv_obj_set_hidden(hs_np_pill, false);
}

static void hs_sync_display_mode(bool active, bool screen_on) {
	if (!hs_media_host) {
		return;
	}
	if (!active) {
		if (hs_media_active) {
			screensaver_host_deactivate();
			lv_obj_set_hidden(hs_media_host, true);
			hs_media_active = false;
		}
		return;
	}

	bool want_media = false;
	bool use_viz = false;
	if (hs_mode == HS_MODE_ALBUM) {
		device_state_t st;
		device_state_get(&st);
		want_media = (st.live || st.current_file[0] != '\0');
		use_viz = false;
	} else if (hs_mode == HS_MODE_VISUALIZER) {
		want_media = screensaver_music_playing();
		use_viz = true;
	}

	if (want_media) {
		if (hs_clock_a_box) lv_obj_set_hidden(hs_clock_a_box, true);
		if (hs_clock_b_box) lv_obj_set_hidden(hs_clock_b_box, true);
		if (hs_clock_c_box) lv_obj_set_hidden(hs_clock_c_box, true);
		if (hs_np_pill) lv_obj_set_hidden(hs_np_pill, true);
		lv_obj_set_hidden(hs_media_host, false);
		if (!hs_media_active || hs_media_viz != use_viz || hs_media_screen_on != screen_on) {
			screensaver_host_activate(use_viz, screen_on);
			hs_media_active = true;
			hs_media_viz = use_viz;
			hs_media_screen_on = screen_on;
		}
		if (hs_cue) {
			lv_obj_set_hidden(hs_cue, use_viz && screensaver_get_visualizer_fullscreen());
		}
	} else {
		if (hs_media_active) {
			screensaver_host_deactivate();
			lv_obj_set_hidden(hs_media_host, true);
			hs_media_active = false;
		}
		if (hs_cue) {
			lv_obj_set_hidden(hs_cue, false);
		}
		hs_apply_clock_visibility();
		hs_update_clock(false);
		hs_update_now_playing();
	}
}

static void hs_update_ota_banner(void) {
	if (!hs_ota_pill) {
		return;
	}
	char tag[32] = "";
	if (!hs_media_active && ota_auto_has_pending(tag, sizeof(tag), NULL, 0)) {
		char msg[80];
		snprintf(msg, sizeof(msg), "%s %s", tr("ota_banner_new"), tag);
		if (hs_ota_lbl) {
			scrolltext_set(hs_ota_lbl, msg);
		}
		lv_obj_set_style_border_color(hs_ota_pill, theme()->accent, 0);
		lv_obj_set_hidden(hs_ota_pill, false);
	} else {
		lv_obj_set_hidden(hs_ota_pill, true);
	}
}

static void hs_ota_open_cb(lv_event_t *e) {
	(void)e;
	ota_auto_open_pending();
}

static void hs_ota_skip_cb(lv_event_t *e) {
	(void)e;
	ota_auto_dismiss_pending();
	hs_update_ota_banner();
}

static void hs_timer_cb(lv_timer_t *t) {
	(void)t;
	bool visible = hs_lock_is_visible() || (lv_screen_active() == homescreen_screen && !player_sheet_is_open());
	if (!visible) {
		return;
	}
	hs_sync_display_mode(true, power_screen_is_on());
	if (!hs_media_active) {
		hs_update_clock(false);
		hs_update_now_playing();
	}
	if (++hs_ota_tick_div >= 5) {
		hs_ota_tick_div = 0;
		hs_update_ota_banner();
	}
}

static void hs_slide_cleanup(void);
static void hs_slide_exec_x(void *var, int32_t v);
static void hs_slide_exec_y(void *var, int32_t v);

static void hs_screen_loaded_cb(lv_event_t *e) {
	(void)e;
	hs_reset_double_tap();
	hs_update_ota_banner();
	if (hs_content) {
		lv_anim_delete(hs_content, hs_slide_exec_x);
		lv_anim_delete(hs_content, hs_slide_exec_y);
		hs_slide_anim_running = false;
		hs_slide_cleanup();
		lv_obj_set_pos(hs_content, 0, 0);
	}
	if (!hs_lock_is_visible() && hs_content && lv_obj_get_parent(hs_content) != homescreen_screen) {
		lv_obj_set_parent(hs_content, homescreen_screen);
	}
	hs_apply_wallpaper_to_ui();
	hs_apply_clock_visibility();
	hs_update_clock(true);
	hs_update_now_playing();
	if (!hs_lock_is_visible()) {
		hs_sync_display_mode(true, power_screen_is_on());
	}
}

static void hs_screen_unloaded_cb(lv_event_t *e) {
	(void)e;
	hs_reset_double_tap();
	if (!hs_lock_is_visible()) {
		hs_sync_display_mode(false, false);
	}
}

// ---------------------------------------------------------------------------
// Button-free directional drag & slide animation on homescreen_screen
//   - Swipe Up   -> Home Screen (hs_content) slides upward, revealing Main Menu
//   - Swipe Left -> Home Screen (hs_content) slides leftward, revealing Main Menu
// ---------------------------------------------------------------------------

static void hs_slide_cleanup(void) {
	if (hs_slide_panel) {
		lv_obj_delete(hs_slide_panel);
		hs_slide_panel = NULL;
	}
	if (hs_menu_snap) {
		lv_draw_buf_destroy(hs_menu_snap);
		hs_menu_snap = NULL;
	}
}

static bool hs_slide_build(void) {
	hs_slide_cleanup();
	if (!main_menu_screen || !hs_content) {
		return false;
	}

	bool glass = theme_is_liquid_glass();
	lv_obj_update_layout(main_menu_screen);
	hs_menu_snap = lv_snapshot_take(main_menu_screen, glass ? LV_COLOR_FORMAT_ARGB8888 : LV_COLOR_FORMAT_RGB565);
	if (!hs_menu_snap) {
		return false;
	}

	hs_slide_panel = lv_obj_create(homescreen_screen);
	lv_obj_remove_style_all(hs_slide_panel);
	lv_obj_set_pos(hs_slide_panel, 0, 0);
	lv_obj_set_size(hs_slide_panel, panel_w, panel_h);
	lv_obj_set_scrollable(hs_slide_panel, false);
	lv_obj_set_clickable(hs_slide_panel, false);
	lv_obj_set_style_bg_color(hs_slide_panel, theme()->screen_bg, 0);
	lv_obj_set_style_bg_opa(hs_slide_panel, LV_OPA_COVER, 0);
	lv_obj_move_to_index(hs_slide_panel, 0);

	if (glass) {
		const lv_image_dsc_t *src = glassbg_source();
		if (src && src->header.w > 0 && src->header.h > 0) {
			lv_obj_t *bg = lv_image_create(hs_slide_panel);
			lv_obj_set_pos(bg, 0, 0);
			lv_obj_set_size(bg, panel_w, panel_h);
			lv_image_set_src(bg, src);
			lv_image_set_scale(bg, LV_SCALE_NONE);
			lv_image_set_inner_align(bg, LV_IMAGE_ALIGN_COVER);
			lv_obj_set_style_image_recolor(bg, lv_color_black(), 0);
			lv_obj_set_style_image_recolor_opa(bg, glassbg_dim_opa(), 0);
			lv_obj_set_clickable(bg, false);
		}
	}

	lv_obj_t *img = lv_image_create(hs_slide_panel);
	lv_image_set_src(img, hs_menu_snap);
	lv_obj_set_pos(img, 0, 0);
	lv_obj_set_clickable(img, false);
	return true;
}

static void hs_slide_exec_x(void *var, int32_t v) {
	lv_obj_set_x((lv_obj_t *)var, v);
}

static void hs_slide_exec_y(void *var, int32_t v) {
	lv_obj_set_y((lv_obj_t *)var, v);
}

static int hs_mode_to_swipe_dir(int mode) {
	switch (mode) {
	case HS_DRAG_DOWN:  return HS_PLAYER_SWIPE_DOWN;
	case HS_DRAG_RIGHT: return HS_PLAYER_SWIPE_RIGHT;
	case HS_DRAG_LEFT:  return HS_PLAYER_SWIPE_LEFT;
	case HS_DRAG_UP:    return HS_PLAYER_SWIPE_UP;
	default:            return HS_PLAYER_SWIPE_OFF;
	}
}

static lv_obj_t *hs_target_for_mode(int mode) {
	if (hs_player_swipe_dir != HS_PLAYER_SWIPE_OFF && hs_mode_to_swipe_dir(mode) == hs_player_swipe_dir) {
		return player_screen;
	}
	if (mode == HS_DRAG_UP || mode == HS_DRAG_LEFT) {
		return main_menu_screen;
	}
	return NULL;
}

static bool hs_mode_is_vertical(int mode) {
	return mode == HS_DRAG_UP || mode == HS_DRAG_DOWN;
}

static int hs_pick_drag_mode(int dx, int dy, int thresh) {
	int adx = LV_ABS(dx);
	int ady = LV_ABS(dy);
	if (ady >= thresh && ady >= adx) {
		return dy < 0 ? HS_DRAG_UP : HS_DRAG_DOWN;
	}
	if (adx >= thresh && adx > ady) {
		return dx < 0 ? HS_DRAG_LEFT : HS_DRAG_RIGHT;
	}
	return HS_DRAG_NONE;
}

static int hs_drag_offset_for(int mode, int dx, int dy) {
	switch (mode) {
	case HS_DRAG_UP:    return clamp_int(dy, -panel_h, 0);
	case HS_DRAG_DOWN:  return clamp_int(dy, 0, panel_h);
	case HS_DRAG_LEFT:  return clamp_int(dx, -panel_w, 0);
	case HS_DRAG_RIGHT: return clamp_int(dx, 0, panel_w);
	default:            return 0;
	}
}

static int hs_drag_end_for(int mode) {
	switch (mode) {
	case HS_DRAG_UP:    return -panel_h;
	case HS_DRAG_DOWN:  return panel_h;
	case HS_DRAG_LEFT:  return -panel_w;
	case HS_DRAG_RIGHT: return panel_w;
	default:            return 0;
	}
}

static bool hs_drag_commits(int mode, int dx, int dy) {
	switch (mode) {
	case HS_DRAG_UP:    return -dy > panel_h / 5;
	case HS_DRAG_DOWN:  return dy > panel_h / 5;
	case HS_DRAG_LEFT:  return -dx > panel_w / 5;
	case HS_DRAG_RIGHT: return dx > panel_w / 5;
	default:            return false;
	}
}

static void hs_slide_commit_done(lv_anim_t *a) {
	(void)a;
	lv_obj_t *target = hs_slide_target_screen ? hs_slide_target_screen : main_menu_screen;
	hs_slide_target_screen = NULL;
	hs_sync_display_mode(false, false);
	switch_screen(target);
	if (hs_content) {
		lv_obj_set_pos(hs_content, 0, 0);
	}
	hs_slide_cleanup();
	hs_slide_anim_running = false;
}

static void hs_slide_cancel_done(lv_anim_t *a) {
	(void)a;
	if (hs_content) {
		lv_obj_set_pos(hs_content, 0, 0);
	}
	hs_slide_cleanup();
	hs_slide_anim_running = false;
}

static void hs_slide_finish(int mode, int from, int to, bool commit) {
	lv_obj_t *target = hs_target_for_mode(mode);
	hs_slide_target_screen = target ? target : main_menu_screen;
	if (!hs_slide_panel || !hs_content) {
		hs_slide_anim_running = false;
		if (hs_content) {
			lv_obj_set_pos(hs_content, 0, 0);
		}
		if (commit) {
			hs_sync_display_mode(false, false);
			switch_screen(hs_slide_target_screen);
		}
		hs_slide_target_screen = NULL;
		return;
	}
	lv_anim_delete(hs_content, hs_slide_exec_x);
	lv_anim_delete(hs_content, hs_slide_exec_y);
	hs_slide_anim_running = true;
	lv_anim_t a;
	lv_anim_init(&a);
	lv_anim_set_var(&a, hs_content);
	lv_anim_set_exec_cb(&a, hs_mode_is_vertical(mode) ? hs_slide_exec_y : hs_slide_exec_x);
	lv_anim_set_values(&a, from, to);
	lv_anim_set_duration(&a, HS_SLIDE_ANIM_MS);
	lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
	lv_anim_set_completed_cb(&a, commit ? hs_slide_commit_done : hs_slide_cancel_done);
	lv_anim_start(&a);
}

static void hs_swipe_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;

	if (code == LV_EVENT_PRESSED) {
		if (hs_slide_anim_running || player_sheet_is_open()) {
			hs_tracking = false;
			return;
		}
		lv_indev_get_point(indev, &hs_swipe_start);
		if (hs_swipe_start.y < HS_TOP_EDGE_GUARD_PX) {
			hs_tracking = false;
			return;
		}
		if (gestures_stock() && hs_swipe_start.y >= panel_h - 24) {
			hs_tracking = false;
			return;
		}
		hs_tracking = true;
		hs_drag_mode = HS_DRAG_NONE;
		hs_swipe_consumed = false;
		return;
	}

	if (!hs_tracking) return;

	lv_point_t pt;
	lv_indev_get_point(indev, &pt);
	int dx = pt.x - hs_swipe_start.x;
	int dy = pt.y - hs_swipe_start.y;

	if (code == LV_EVENT_PRESSING) {
		if (hs_drag_mode == HS_DRAG_NONE) {
			int cand = hs_pick_drag_mode(dx, dy, HS_DRAG_ENGAGE_PX);
			if (cand == HS_DRAG_NONE) return;
			lv_obj_t *target = hs_target_for_mode(cand);
			if (!target) {
				hs_tracking = false;
				return;
			}
			hs_drag_mode = cand;
			hs_swipe_consumed = true;
			hs_reset_double_tap();
			if (target == main_menu_screen && !hs_slide_build()) {
				hs_drag_mode = HS_DRAG_NONE;
				hs_tracking = false;
				return;
			}
		}
		if (hs_content) {
			int off = hs_drag_offset_for(hs_drag_mode, dx, dy);
			if (hs_mode_is_vertical(hs_drag_mode)) {
				lv_obj_set_pos(hs_content, 0, off);
			} else {
				lv_obj_set_pos(hs_content, off, 0);
			}
		}
		return;
	}

	if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
		hs_tracking = false;
		int mode = hs_drag_mode;
		hs_drag_mode = HS_DRAG_NONE;

		if (mode == HS_DRAG_NONE) {
			if (code == LV_EVENT_RELEASED) {
				int fm = hs_pick_drag_mode(dx, dy, HS_SWIPE_MIN_PX);
				lv_obj_t *target = hs_target_for_mode(fm);
				if (target) {
					hs_swipe_consumed = true;
					hs_reset_double_tap();
					if (target == player_screen) {
						hs_sync_display_mode(false, false);
						switch_screen(player_screen);
					} else if (hs_slide_build()) {
						lv_obj_set_pos(hs_content, 0, 0);
						hs_slide_finish(fm, 0, hs_drag_end_for(fm), true);
					} else {
						hs_sync_display_mode(false, false);
						switch_screen(main_menu_screen);
					}
				} else {
					hs_handle_empty_tap(e, hs_swipe_start, pt);
				}
			} else {
				hs_reset_double_tap();
			}
			return;
		}

		hs_reset_double_tap();
		lv_obj_t *target = hs_target_for_mode(mode);
		int cur = hs_drag_offset_for(mode, dx, dy);
		bool commit = (code == LV_EVENT_RELEASED) && hs_drag_commits(mode, dx, dy);
		if (target == player_screen) {
			if (hs_content) lv_obj_set_pos(hs_content, 0, 0);
			if (commit) {
				hs_sync_display_mode(false, false);
				switch_screen(player_screen);
			}
			return;
		}
		hs_slide_finish(mode, cur, commit ? hs_drag_end_for(mode) : 0, commit);
	}
}

static void hs_np_clicked_cb(lv_event_t *e) {
	(void)e;
	hs_reset_double_tap();
	if (hs_swipe_consumed) {
		hs_swipe_consumed = false;
		return;
	}
	if (hs_lock_is_visible()) {
		hs_lock_finish_dismiss();
		if (!player_sheet_is_open()) {
			switch_screen(player_screen);
		}
		return;
	}
	hs_sync_display_mode(false, false);
	switch_screen(player_screen);
}

// ---------------------------------------------------------------------------
// Wake-lock overlay on lv_layer_top() (returns directly to previous task)
// ---------------------------------------------------------------------------

static void hs_lock_finish_dismiss(void) {
	hs_reset_double_tap();
	if (!hs_lock_overlay) {
		return;
	}
	lv_anim_delete(hs_lock_overlay, hs_slide_exec_x);
	lv_anim_delete(hs_lock_overlay, hs_slide_exec_y);
	hs_lock_anim_running = false;
	hs_lock_dismissing = false;
	lv_obj_set_hidden(hs_lock_overlay, true);
	lv_obj_set_pos(hs_lock_overlay, 0, 0);
	if (hs_content && lv_obj_get_parent(hs_content) != homescreen_screen) {
		lv_obj_set_parent(hs_content, homescreen_screen);
	}
	bool on_home = (lv_screen_active() == homescreen_screen && !player_sheet_is_open());
	hs_sync_display_mode(on_home, true);
	power_notify_activity();
	if (videoplayer_ui_is_suspended()) {
		videoplayer_ui_resume();
	}
}

static void hs_lock_anim_done_cb(lv_anim_t *a) {
	(void)a;
	if (hs_lock_dismissing) {
		bool open_p = hs_lock_open_player;
		hs_lock_open_player = false;
		hs_lock_finish_dismiss();
		if (open_p && !player_sheet_is_open()) {
			switch_screen(player_screen);
		}
	} else {
		lv_obj_set_pos(hs_lock_overlay, 0, 0);
		hs_lock_anim_running = false;
	}
}

static void hs_lock_slide_finish(int mode, int from, int to, bool dismiss) {
	if (!hs_lock_overlay) {
		return;
	}
	lv_anim_delete(hs_lock_overlay, hs_slide_exec_x);
	lv_anim_delete(hs_lock_overlay, hs_slide_exec_y);
	hs_lock_anim_running = true;
	hs_lock_dismissing = dismiss;
	lv_anim_t a;
	lv_anim_init(&a);
	lv_anim_set_var(&a, hs_lock_overlay);
	lv_anim_set_exec_cb(&a, hs_mode_is_vertical(mode) ? hs_slide_exec_y : hs_slide_exec_x);
	lv_anim_set_values(&a, from, to);
	lv_anim_set_duration(&a, HS_SLIDE_ANIM_MS);
	lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
	lv_anim_set_completed_cb(&a, hs_lock_anim_done_cb);
	lv_anim_start(&a);
}

static void hs_lock_drag_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;

	if (code == LV_EVENT_PRESSED) {
		power_notify_activity();
		if (hs_lock_anim_running) {
			hs_lock_tracking = false;
			return;
		}
		lv_indev_get_point(indev, &hs_lock_start);
		lv_anim_delete(hs_lock_overlay, hs_slide_exec_x);
		lv_anim_delete(hs_lock_overlay, hs_slide_exec_y);
		hs_lock_tracking = true;
		hs_lock_drag_mode = HS_DRAG_NONE;
		hs_swipe_consumed = false;
		return;
	}

	if (!hs_lock_tracking) return;

	lv_point_t pt;
	lv_indev_get_point(indev, &pt);
	int dx = pt.x - hs_lock_start.x;
	int dy = pt.y - hs_lock_start.y;

	if (code == LV_EVENT_PRESSING) {
		if (hs_lock_drag_mode == HS_DRAG_NONE) {
			int cand = hs_pick_drag_mode(dx, dy, HS_DRAG_ENGAGE_PX);
			if (cand == HS_DRAG_NONE) return;
			if (!hs_target_for_mode(cand)) {
				hs_lock_tracking = false;
				return;
			}
			hs_lock_drag_mode = cand;
			hs_swipe_consumed = true;
			hs_reset_double_tap();
		}
		int off = hs_drag_offset_for(hs_lock_drag_mode, dx, dy);
		if (hs_mode_is_vertical(hs_lock_drag_mode)) {
			lv_obj_set_pos(hs_lock_overlay, 0, off);
		} else {
			lv_obj_set_pos(hs_lock_overlay, off, 0);
		}
		return;
	}

	if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
		hs_lock_tracking = false;
		int mode = hs_lock_drag_mode;
		hs_lock_drag_mode = HS_DRAG_NONE;

		if (mode == HS_DRAG_NONE) {
			if (code == LV_EVENT_RELEASED) {
				int fm = hs_pick_drag_mode(dx, dy, HS_SWIPE_MIN_PX);
				lv_obj_t *target = hs_target_for_mode(fm);
				if (target) {
					hs_swipe_consumed = true;
					hs_reset_double_tap();
					hs_lock_open_player = (target == player_screen);
					hs_lock_slide_finish(fm, 0, hs_drag_end_for(fm), true);
				} else {
					hs_handle_empty_tap(e, hs_lock_start, pt);
				}
			} else {
				hs_reset_double_tap();
			}
			return;
		}

		hs_reset_double_tap();
		lv_obj_t *target = hs_target_for_mode(mode);
		int cur = hs_drag_offset_for(mode, dx, dy);
		bool dismiss = (code == LV_EVENT_RELEASED) && hs_drag_commits(mode, dx, dy);
		hs_lock_open_player = dismiss && (target == player_screen);
		hs_lock_slide_finish(mode, cur, dismiss ? hs_drag_end_for(mode) : 0, dismiss);
	}
}

bool homescreen_wake_prepare(void) {
	hs_reset_double_tap();
	if (!hs_content || !hs_lock_overlay) {
		return false;
	}
	lv_anim_delete(hs_content, hs_slide_exec_x);
	lv_anim_delete(hs_content, hs_slide_exec_y);
	hs_slide_anim_running = false;
	hs_slide_cleanup();
	lv_obj_set_pos(hs_content, 0, 0);

	bool waking = power_screen_is_on();
	if (!hs_enabled || !hs_wake_lock) {
		if (hs_lock_is_visible()) {
			hs_lock_finish_dismiss();
		}
		if (lv_screen_active() == homescreen_screen && !player_sheet_is_open()) {
			hs_sync_display_mode(true, waking);
		}
		return false;
	}

	if (glassbg_random_enabled()) {
		glassbg_pick_random();
	}

	// Already on the root Home Screen (no Now Playing sheet on top): refresh
	// in place rather than stacking a duplicate wake overlay on top of it.
	if (lv_screen_active() == homescreen_screen && !player_sheet_is_open() && !hs_lock_is_visible()) {
		if (lv_obj_get_parent(hs_content) != homescreen_screen) {
			lv_obj_set_parent(hs_content, homescreen_screen);
		}
		hs_apply_wallpaper_to_ui();
		hs_update_clock(true);
		hs_update_now_playing();
		hs_sync_display_mode(true, waking);
		return true;
	}

	// Raise unified Home Screen lock overlay over whatever task was active.
	if (lv_obj_get_parent(hs_content) != hs_lock_overlay) {
		lv_obj_set_parent(hs_content, hs_lock_overlay);
	}
	lv_anim_delete(hs_lock_overlay, hs_slide_exec_x);
	lv_anim_delete(hs_lock_overlay, hs_slide_exec_y);
	hs_lock_anim_running = false;
	hs_lock_dismissing = false;
	lv_obj_set_pos(hs_lock_overlay, 0, 0);
	lv_obj_set_hidden(hs_lock_overlay, false);
	lv_obj_move_foreground(hs_lock_overlay);
	hs_apply_wallpaper_to_ui();
	hs_update_clock(true);
	hs_update_now_playing();
	hs_sync_display_mode(true, waking);
	return true;
}

// ---------------------------------------------------------------------------
// Settings > Home screen (homescreen_settings_screen)
// ---------------------------------------------------------------------------

static void hs_refresh_settings_summary(void) {
	if (set_enable_sw) {
		if (hs_enabled) lv_obj_add_state(set_enable_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_enable_sw, LV_STATE_CHECKED);
	}
	if (set_wake_sw) {
		if (hs_wake_lock) lv_obj_add_state(set_wake_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_wake_sw, LV_STATE_CHECKED);
	}
	if (set_dtap_sleep_sw) {
		if (hs_double_tap_sleep) lv_obj_add_state(set_dtap_sleep_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_dtap_sleep_sw, LV_STATE_CHECKED);
	}
	if (set_clock_widget_sw) {
		if (hs_clock_widget) lv_obj_add_state(set_clock_widget_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_clock_widget_sw, LV_STATE_CHECKED);
	}
	if (set_np_sw) {
		if (hs_mini_player_on) lv_obj_add_state(set_np_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_np_sw, LV_STATE_CHECKED);
	}
	for (int i = 0; i < HS_MODE_COUNT; i++) {
		if (set_mode_pills[i]) {
			settingsrow_pill_active(set_mode_pills[i], hs_mode == i);
		}
	}
	screensaver_style_t art_style = screensaver_style();
	if (set_album_fill_pill) settingsrow_pill_active(set_album_fill_pill, art_style == SCREENSAVER_STYLE_FILL);
	if (set_album_framed_pill) settingsrow_pill_active(set_album_framed_pill, art_style == SCREENSAVER_STYLE_FRAMED);
	if (set_album_player_pill) settingsrow_pill_active(set_album_player_pill, art_style == SCREENSAVER_STYLE_SYNC_PLAYER);

	screensaver_viz_style_t vstyle = screensaver_visualizer_style();
	for (size_t i = 0; i < sizeof(hs_viz_styles) / sizeof(hs_viz_styles[0]); i++) {
		if (set_viz_style_pills[i]) {
			settingsrow_pill_active(set_viz_style_pills[i], i == (size_t)vstyle);
		}
	}
	unsigned vlayers = screensaver_visualizer_layers();
	for (size_t i = 0; i < sizeof(hs_viz_layers) / sizeof(hs_viz_layers[0]); i++) {
		if (set_viz_layer_pills[i]) {
			settingsrow_pill_active(set_viz_layer_pills[i], (vlayers & hs_viz_layers[i].layer) != 0);
		}
	}
	if (set_viz_full_sw) {
		if (screensaver_get_visualizer_fullscreen()) lv_obj_add_state(set_viz_full_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_viz_full_sw, LV_STATE_CHECKED);
	}
	for (int i = 0; i < HS_CLOCK_COUNT; i++) {
		if (set_clock_pills[i]) {
			settingsrow_pill_active(set_clock_pills[i], hs_clock_style == i);
		}
	}

	if (set_wake_row) lv_obj_set_hidden(set_wake_row, !hs_enabled);
	if (set_dtap_sleep_row) lv_obj_set_hidden(set_dtap_sleep_row, !hs_enabled);
	if (set_mode_card) lv_obj_set_hidden(set_mode_card, !hs_enabled);
	if (set_album_card) lv_obj_set_hidden(set_album_card, !hs_enabled || hs_mode != HS_MODE_ALBUM);
	if (set_viz_card) lv_obj_set_hidden(set_viz_card, !hs_enabled || hs_mode != HS_MODE_VISUALIZER);
	if (set_viz_layers_group) {
		lv_obj_set_hidden(set_viz_layers_group,
						  !hs_enabled || hs_mode != HS_MODE_VISUALIZER || vstyle != SCREENSAVER_VIZ_STYLE_FILAMENTS);
	}
	if (set_viz_full_row) lv_obj_set_hidden(set_viz_full_row, !hs_enabled || hs_mode != HS_MODE_VISUALIZER);
	if (set_clock_widget_row) lv_obj_set_hidden(set_clock_widget_row, !hs_enabled);
	if (set_clock_style_card) lv_obj_set_hidden(set_clock_style_card, !hs_enabled || !hs_clock_widget);
	for (int i = 0; i < HS_POS_COUNT; i++) {
		if (set_clock_pos_pills[i]) settingsrow_pill_active(set_clock_pos_pills[i], hs_clock_pos == i);
	}
	for (int i = 0; i < HS_SIZE_COUNT; i++) {
		if (set_clock_size_pills[i]) settingsrow_pill_active(set_clock_size_pills[i], hs_clock_size == i);
	}
	for (int i = 0; i < HS_CBG_COUNT; i++) {
		if (set_clock_bg_pills[i]) settingsrow_pill_active(set_clock_bg_pills[i], hs_clock_bg == i);
	}
	if (set_clock_pos_card) lv_obj_set_hidden(set_clock_pos_card, !hs_enabled || !hs_clock_widget);
	for (int i = 0; i < HS_HALIGN_COUNT; i++) {
		if (set_clock_align_pills[i]) settingsrow_pill_active(set_clock_align_pills[i], hs_clock_align == i);
	}
	if (set_clock_align_card) lv_obj_set_hidden(set_clock_align_card, !hs_enabled || !hs_clock_widget);
	if (set_seconds_sw) {
		if (hs_show_seconds) lv_obj_add_state(set_seconds_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_seconds_sw, LV_STATE_CHECKED);
	}
	if (set_seconds_row) lv_obj_set_hidden(set_seconds_row, !hs_enabled || !hs_clock_widget);
	if (set_custom_val) {
		lv_label_set_text(set_custom_val, hs_custom_text[0] ? hs_custom_text : tr("homescreen_custom_text_empty"));
	}
	if (set_custom_row) lv_obj_set_hidden(set_custom_row, !hs_enabled);
	if (set_clock_size_card) lv_obj_set_hidden(set_clock_size_card, !hs_enabled || !hs_clock_widget);
	if (set_clock_bg_card) lv_obj_set_hidden(set_clock_bg_card, !hs_enabled || !hs_clock_widget);
	if (set_clock_font_card) lv_obj_set_hidden(set_clock_font_card, !hs_enabled || !hs_clock_widget);
	if (set_wallpaper_row) lv_obj_set_hidden(set_wallpaper_row, !hs_enabled || hs_mode == HS_MODE_BLACK);
	if (set_clock_font_row) {
		const char *cur = fonts_section_choice(FONT_SECTION_CLOCK);
		uint32_t cnt = lv_obj_get_child_count(set_clock_font_row);
		for (uint32_t i = 0; i < cnt; i++) {
			lv_obj_t *pill = lv_obj_get_child(set_clock_font_row, (int32_t)i);
			const char *pid = (const char *)lv_obj_get_user_data(pill);
			bool active = (pid && cur) ? (strcmp(pid, cur) == 0) : (!pid && (!cur || !cur[0]));
			settingsrow_pill_active(pill, active);
		}
	}
	for (int i = 0; i < HS_PLAYER_SWIPE_COUNT; i++) {
		if (set_swipe_pills[i]) {
			settingsrow_pill_active(set_swipe_pills[i], hs_player_swipe_dir == i);
		}
	}
	if (set_rand_bg_sw) {
		if (glassbg_random_enabled()) lv_obj_add_state(set_rand_bg_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(set_rand_bg_sw, LV_STATE_CHECKED);
	}
	if (set_np_row) lv_obj_set_hidden(set_np_row, !hs_enabled);
	if (set_swipe_card) lv_obj_set_hidden(set_swipe_card, !hs_enabled);
	if (set_rand_bg_row) lv_obj_set_hidden(set_rand_bg_row, !hs_enabled || hs_mode == HS_MODE_BLACK);
}

static void set_enable_cb(lv_event_t *e) {
	hs_enabled = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	hs_save_config();
	hs_refresh_settings_summary();
	theme_repaint();
}

static void set_wake_cb(lv_event_t *e) {
	hs_wake_lock = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	hs_save_config();
	hs_refresh_settings_summary();
}

static void set_dtap_sleep_cb(lv_event_t *e) {
	hs_double_tap_sleep = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	hs_reset_double_tap();
	hs_save_config();
	hs_refresh_settings_summary();
}

static void set_mode_pill_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	int mode = (int)(intptr_t)lv_event_get_user_data(e);
	if (mode < 0 || mode >= HS_MODE_COUNT) return;
	hs_mode = mode;
	hs_save_config();
	hs_media_active = false;
	hs_apply_wallpaper_to_ui();
	hs_refresh_settings_summary();
}

static void set_album_style_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	screensaver_set_style((screensaver_style_t)(intptr_t)lv_event_get_user_data(e));
	hs_media_active = false;
	hs_refresh_settings_summary();
}

static void set_viz_style_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	screensaver_set_visualizer_style((screensaver_viz_style_t)(intptr_t)lv_event_get_user_data(e));
	hs_media_active = false;
	hs_refresh_settings_summary();
}

static void set_viz_layer_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	unsigned layer = (unsigned)(intptr_t)lv_event_get_user_data(e);
	screensaver_set_visualizer_layers(screensaver_visualizer_layers() ^ layer);
	hs_refresh_settings_summary();
}

static void set_viz_full_cb(lv_event_t *e) {
	screensaver_set_visualizer_fullscreen(lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED));
	hs_refresh_settings_summary();
}

static void set_clock_widget_cb(lv_event_t *e) {
	hs_clock_widget = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	hs_save_config();
	hs_apply_clock_visibility();
	hs_update_clock(true);
	hs_refresh_settings_summary();
}

static void set_clock_pill_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	int style = (int)(intptr_t)lv_event_get_user_data(e);
	if (style < 0 || style >= HS_CLOCK_COUNT) return;
	hs_clock_style = style;
	hs_save_config();
	hs_apply_clock_visibility();
	hs_update_clock(true);
	hs_refresh_settings_summary();
}

static void set_np_cb(lv_event_t *e) {
	hs_mini_player_on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	hs_save_config();
	hs_update_now_playing();
	hs_apply_clock_layout();
}

static void set_clock_pos_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	hs_clock_pos = clamp_int((int)(intptr_t)lv_event_get_user_data(e), 0, HS_POS_COUNT - 1);
	hs_save_config();
	hs_apply_clock_layout();
	hs_refresh_settings_summary();
}

static void set_clock_align_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	hs_clock_align = clamp_int((int)(intptr_t)lv_event_get_user_data(e), 0, HS_HALIGN_COUNT - 1);
	hs_save_config();
	hs_apply_clock_layout();
	hs_refresh_settings_summary();
}

static void set_seconds_cb(lv_event_t *e) {
	hs_show_seconds = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	hs_save_config();
	hs_update_clock(true);
	hs_refresh_settings_summary();
}

void homescreen_set_plugin_subline(const char *plugin_id, const char *text, uint32_t rgb_hex) {
	if (text && text[0]) {
		snprintf(hs_plugin_subline_owner, sizeof(hs_plugin_subline_owner), "%s", plugin_id ? plugin_id : "");
		snprintf(hs_plugin_subline_text, sizeof(hs_plugin_subline_text), "%s", text);
		hs_plugin_subline_rgb = rgb_hex;
	} else {
		if (!plugin_id || !hs_plugin_subline_owner[0] || strcmp(plugin_id, hs_plugin_subline_owner) == 0) {
			hs_plugin_subline_owner[0] = '\0';
			hs_plugin_subline_text[0] = '\0';
			hs_plugin_subline_rgb = 0;
		}
	}
	hs_update_clock(true);
	hs_apply_clock_layout();
}

static void hs_text_close(void) {
	if (hs_text_modal) lv_obj_set_hidden(hs_text_modal, true);
	if (hs_text_kb) keyboard_set_visible(hs_text_kb, false);
}

static void hs_text_save_cb(lv_event_t *e) {
	(void)e;
	if (hs_text_ta) {
		const char *txt = lv_textarea_get_text(hs_text_ta);
		snprintf(hs_custom_text, sizeof(hs_custom_text), "%s", txt ? txt : "");
	}
	hs_save_config();
	hs_text_close();
	hs_apply_clock_layout();
	hs_refresh_settings_summary();
	toast_success("homescreen_saved");
}

static void hs_text_clear_cb(lv_event_t *e) {
	(void)e;
	hs_custom_text[0] = '\0';
	if (hs_text_ta) lv_textarea_set_text(hs_text_ta, "");
	hs_save_config();
	hs_text_close();
	hs_apply_clock_layout();
	hs_refresh_settings_summary();
}

static void hs_text_cancel_cb(lv_event_t *e) {
	(void)e;
	hs_text_close();
}

static void set_custom_open_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active() || !hs_text_modal || !hs_text_ta) return;
	lv_textarea_set_text(hs_text_ta, hs_custom_text);
	lv_obj_set_hidden(hs_text_modal, false);
	lv_obj_move_foreground(hs_text_modal);
	if (hs_text_kb) {
		keyboard_reset(hs_text_kb);
		keyboard_fit_accept_text(hs_text_kb);
		keyboard_set_visible(hs_text_kb, true);
	}
}

void homescreen_reload_settings(void) {
	hs_load_config();
	fonts_set_clock_scale(hs_clock_size);
	hs_apply_wallpaper_to_ui();
	hs_apply_clock_visibility();
	hs_apply_clock_layout();
	hs_update_clock(true);
	hs_update_now_playing();
	hs_refresh_settings_summary();
}

static void set_clock_size_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	hs_clock_size = clamp_int((int)(intptr_t)lv_event_get_user_data(e), 0, HS_SIZE_COUNT - 1);
	hs_save_config();
	fonts_set_clock_scale(hs_clock_size);
	hs_apply_clock_layout();
	hs_update_clock(true);
	hs_refresh_settings_summary();
}

static void set_clock_bg_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	hs_clock_bg = clamp_int((int)(intptr_t)lv_event_get_user_data(e), 0, HS_CBG_COUNT - 1);
	hs_save_config();
	hs_apply_clock_layout();
	hs_refresh_settings_summary();
}

static char hs_font_ids[16][104];

static void set_clock_font_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	const char *id = (const char *)lv_event_get_user_data(e);
	if (!id) id = FONT_INHERIT_ID;
	if (fonts_set_section_face(FONT_SECTION_CLOCK, id)) {
		config_set("ui", "clock_font", id);
		config_save();
		hs_apply_clock_layout();
		hs_update_clock(true);
	}
	hs_refresh_settings_summary();
}

static void hs_rebuild_clock_font_pills(void) {
	if (!set_clock_font_row) return;
	lv_obj_clean(set_clock_font_row);

	const char *ids[15];
	const char *labels[15];
	int n = fonts_choices(ids, labels, 15);

	lv_obj_t *inherit_pill = settingsrow_pill(set_clock_font_row, "appearance_font_inherit", 0, set_clock_font_cb);
	lv_obj_set_user_data(inherit_pill, (void *)"");
	lv_obj_remove_event_cb(inherit_pill, set_clock_font_cb);
	lv_obj_add_event_cb(inherit_pill, set_clock_font_cb, LV_EVENT_CLICKED, (void *)"");

	for (int i = 0; i < n && i < 15; i++) {
		snprintf(hs_font_ids[i], sizeof(hs_font_ids[i]), "%s", ids[i]);
		lv_obj_t *pill = lv_btn_create(set_clock_font_row);
		lv_obj_set_size(pill, LV_SIZE_CONTENT, 32);
		lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_pad_hor(pill, 12, 0);
		lv_obj_set_style_pad_ver(pill, 0, 0);
		lv_obj_set_style_shadow_width(pill, 0, 0);
		lv_obj_set_style_border_width(pill, 0, 0);
		lv_obj_t *lbl = lv_label_create(pill);
		lv_label_set_text(lbl, labels[i]);
		lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
		lv_obj_center(lbl);
		lv_obj_set_user_data(pill, hs_font_ids[i]);
		lv_obj_add_event_cb(pill, set_clock_font_cb, LV_EVENT_CLICKED, hs_font_ids[i]);
	}
	hs_refresh_settings_summary();
}

static void hs_settings_loaded_cb(lv_event_t *e) {
	(void)e;
	hs_rebuild_clock_font_pills();
	hs_refresh_settings_summary();
}

static void set_swipe_pill_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) return;
	int dir = (int)(intptr_t)lv_event_get_user_data(e);
	if (dir < 0 || dir >= HS_PLAYER_SWIPE_COUNT) return;
	hs_player_swipe_dir = dir;
	hs_save_config();
	hs_refresh_settings_summary();
}

static void set_rand_bg_cb(lv_event_t *e) {
	bool on = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	glassbg_set_random(on);
	if (on) {
		glassbg_pick_random();
		hs_apply_wallpaper_to_ui();
	}
}

static void hs_refresh_theme(void) {
	hs_refresh_settings_summary();
	hs_apply_wallpaper_to_ui();
}

// ---------------------------------------------------------------------------
// Screen builders
// ---------------------------------------------------------------------------

static void style_clock_card(lv_obj_t *card, int radius, int pad_h, int pad_v) {
	lv_obj_set_style_bg_color(card, lv_color_make(12, 16, 28), 0);
	lv_obj_set_style_bg_opa(card, LV_OPA_50, 0);
	lv_obj_set_style_border_color(card, lv_color_white(), 0);
	lv_obj_set_style_border_opa(card, LV_OPA_30, 0);
	lv_obj_set_style_border_width(card, 1, 0);
	lv_obj_set_style_radius(card, radius, 0);
	lv_obj_set_style_pad_hor(card, pad_h, 0);
	lv_obj_set_style_pad_ver(card, pad_v, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_clickable(card, false);
}

static lv_obj_t *add_clock_divider(lv_obj_t *parent, int width) {
	lv_obj_t *line = lv_obj_create(parent);
	lv_obj_remove_style_all(line);
	lv_obj_set_size(line, width, 1);
	lv_obj_set_style_bg_color(line, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(line, LV_OPA_20, 0);
	lv_obj_set_scrollable(line, false);
	lv_obj_set_clickable(line, false);
	return line;
}

static void build_home_screen(gui_config_t *cfg) {
	lv_obj_set_style_bg_color(homescreen_screen, lv_color_make(9, 11, 16), 0);
	lv_obj_set_style_bg_opa(homescreen_screen, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(homescreen_screen, false);
	lv_obj_set_clickable(homescreen_screen, true);

	hs_content = lv_obj_create(homescreen_screen);
	lv_obj_remove_style_all(hs_content);
	lv_obj_set_pos(hs_content, 0, 0);
	lv_obj_set_size(hs_content, cfg->screen_width, cfg->screen_height);
	lv_obj_set_style_bg_color(hs_content, lv_color_make(9, 11, 16), 0);
	lv_obj_set_style_bg_opa(hs_content, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(hs_content, false);
	lv_obj_set_clickable(hs_content, false);
	lv_obj_set_event_bubble(hs_content, true);

	hs_bg_img = lv_image_create(hs_content);
	lv_obj_set_pos(hs_bg_img, 0, 0);
	lv_obj_set_size(hs_bg_img, cfg->screen_width, cfg->screen_height);
	lv_obj_set_clickable(hs_bg_img, false);

	hs_scrim = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_scrim);
	lv_obj_set_pos(hs_scrim, 0, 0);
	lv_obj_set_size(hs_scrim, cfg->screen_width, cfg->screen_height);
	lv_obj_set_style_bg_color(hs_scrim, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(hs_scrim, LV_OPA_20, 0);
	lv_obj_set_clickable(hs_scrim, false);

	hs_top_strip = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_top_strip);
	lv_obj_set_pos(hs_top_strip, 0, 0);
	lv_obj_set_size(hs_top_strip, cfg->screen_width, cfg->top_bar_height + 4);
	lv_obj_set_style_bg_color(hs_top_strip, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(hs_top_strip, LV_OPA_30, 0);
	lv_obj_set_clickable(hs_top_strip, false);

	hs_ota_pill = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_ota_pill);
	lv_obj_set_size(hs_ota_pill, cfg->screen_width - 28, 34);
	lv_obj_align(hs_ota_pill, LV_ALIGN_TOP_MID, 0, cfg->top_bar_height + 8);
	lv_obj_set_style_bg_color(hs_ota_pill, lv_color_make(16, 22, 34), 0);
	lv_obj_set_style_bg_opa(hs_ota_pill, LV_OPA_80, 0);
	lv_obj_set_style_border_color(hs_ota_pill, theme()->accent, 0);
	lv_obj_set_style_border_opa(hs_ota_pill, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(hs_ota_pill, 1, 0);
	lv_obj_set_style_radius(hs_ota_pill, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_hor(hs_ota_pill, 12, 0);
	lv_obj_set_style_pad_gap(hs_ota_pill, 8, 0);
	lv_obj_set_flex_flow(hs_ota_pill, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(hs_ota_pill, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_clickable(hs_ota_pill, true);
	lv_obj_set_event_bubble(hs_ota_pill, false);
	lv_obj_add_event_cb(hs_ota_pill, hs_ota_open_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_set_hidden(hs_ota_pill, true);

	hs_ota_lbl = lv_label_create(hs_ota_pill);
	lv_obj_set_flex_grow(hs_ota_lbl, 1);
	lv_obj_set_height(hs_ota_lbl, lv_font_get_line_height(&font_ui_14));
	lv_obj_set_style_text_font(hs_ota_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(hs_ota_lbl, lv_color_white(), 0);
	lv_obj_set_clickable(hs_ota_lbl, false);
	scrolltext_apply(hs_ota_lbl);

	hs_ota_skip_btn = lv_btn_create(hs_ota_pill);
	lv_obj_remove_style_all(hs_ota_skip_btn);
	lv_obj_set_size(hs_ota_skip_btn, 22, 22);
	lv_obj_set_style_bg_color(hs_ota_skip_btn, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(hs_ota_skip_btn, LV_OPA_20, 0);
	lv_obj_set_style_radius(hs_ota_skip_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_clickable(hs_ota_skip_btn, true);
	lv_obj_set_event_bubble(hs_ota_skip_btn, false);
	lv_obj_add_event_cb(hs_ota_skip_btn, hs_ota_skip_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *skip_lbl = lv_label_create(hs_ota_skip_btn);
	lv_obj_set_style_text_font(skip_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(skip_lbl, lv_color_white(), 0);
	lv_label_set_text(skip_lbl, "×");
	lv_obj_center(skip_lbl);

	// --- Clock Style A (Modern horizontal inside glass card) ---
	hs_clock_a_box = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_clock_a_box);
	lv_obj_set_size(hs_clock_a_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_style_min_width(hs_clock_a_box, 200, 0);
	lv_obj_set_style_max_width(hs_clock_a_box, cfg->screen_width - 24, 0);
	lv_obj_align(hs_clock_a_box, LV_ALIGN_TOP_MID, 0, 48);
	style_clock_card(hs_clock_a_box, 16, 16, 10);
	lv_obj_set_flex_flow(hs_clock_a_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(hs_clock_a_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_row(hs_clock_a_box, 5, 0);

	lv_obj_t *time_wrap = lv_obj_create(hs_clock_a_box);
	lv_obj_remove_style_all(time_wrap);
	lv_obj_set_size(time_wrap, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_scrollable(time_wrap, false);
	lv_obj_set_clickable(time_wrap, false);

	hs_clock_a_time_shadow = lv_label_create(time_wrap);
	lv_obj_add_flag(hs_clock_a_time_shadow, LV_OBJ_FLAG_FLOATING);
	lv_obj_align(hs_clock_a_time_shadow, LV_ALIGN_CENTER, 1, 1);
	lv_obj_set_style_text_font(hs_clock_a_time_shadow, &font_clock_time, 0);
	lv_obj_set_style_text_color(hs_clock_a_time_shadow, lv_color_black(), 0);
	lv_obj_set_style_text_opa(hs_clock_a_time_shadow, LV_OPA_60, 0);
	lv_obj_set_clickable(hs_clock_a_time_shadow, false);

	hs_clock_a_time = lv_label_create(time_wrap);
	lv_obj_set_style_text_font(hs_clock_a_time, &font_clock_time, 0);
	lv_obj_set_style_text_color(hs_clock_a_time, lv_color_white(), 0);
	lv_obj_set_clickable(hs_clock_a_time, false);

	add_clock_divider(hs_clock_a_box, 148);

	hs_clock_a_date = lv_label_create(hs_clock_a_box);
	lv_obj_set_style_text_font(hs_clock_a_date, &font_clock_date, 0);
	lv_obj_set_style_text_color(hs_clock_a_date, lv_color_white(), 0);
	lv_obj_set_clickable(hs_clock_a_date, false);

	hs_clock_a_lunar = lv_label_create(hs_clock_a_box);
	lv_obj_set_style_text_font(hs_clock_a_lunar, &font_ui_14, 0);
	lv_obj_set_style_text_color(hs_clock_a_lunar, lv_color_make(200, 220, 255), 0);
	lv_obj_set_clickable(hs_clock_a_lunar, false);
	lv_obj_set_hidden(hs_clock_a_lunar, true);

	// --- Clock Style B (2-line colorful inside glass card) ---
	hs_clock_b_box = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_clock_b_box);
	lv_obj_set_size(hs_clock_b_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_style_min_width(hs_clock_b_box, 178, 0);
	lv_obj_set_style_max_width(hs_clock_b_box, cfg->screen_width - 24, 0);
	lv_obj_align(hs_clock_b_box, LV_ALIGN_TOP_MID, 0, 44);
	style_clock_card(hs_clock_b_box, 16, 18, 10);
	lv_obj_set_flex_flow(hs_clock_b_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(hs_clock_b_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_row(hs_clock_b_box, 2, 0);

	hs_clock_b_hour = lv_label_create(hs_clock_b_box);
	lv_obj_set_style_text_font(hs_clock_b_hour, &font_clock_time, 0);
	lv_obj_set_style_text_color(hs_clock_b_hour, lv_color_make(186, 230, 253), 0);
	lv_obj_set_clickable(hs_clock_b_hour, false);

	hs_clock_b_min = lv_label_create(hs_clock_b_box);
	lv_obj_set_style_text_font(hs_clock_b_min, &font_clock_time, 0);
	lv_obj_set_style_text_color(hs_clock_b_min, lv_color_make(249, 168, 212), 0);
	lv_obj_set_clickable(hs_clock_b_min, false);

	lv_obj_t *b_div = add_clock_divider(hs_clock_b_box, 140);
	lv_obj_set_style_margin_top(b_div, 3, 0);
	lv_obj_set_style_margin_bottom(b_div, 2, 0);

	hs_clock_b_date = lv_label_create(hs_clock_b_box);
	lv_obj_set_style_text_font(hs_clock_b_date, &font_clock_date, 0);
	lv_obj_set_style_text_color(hs_clock_b_date, lv_color_white(), 0);
	lv_obj_set_clickable(hs_clock_b_date, false);

	hs_clock_b_lunar = lv_label_create(hs_clock_b_box);
	lv_obj_set_style_text_font(hs_clock_b_lunar, &font_ui_14, 0);
	lv_obj_set_style_text_color(hs_clock_b_lunar, lv_color_make(200, 220, 255), 0);
	lv_obj_set_clickable(hs_clock_b_lunar, false);
	lv_obj_set_hidden(hs_clock_b_lunar, true);

	// --- Clock Style C (Analog frosted dial + digital readout pill) ---
	memset(&analog_dsc, 0, sizeof(analog_dsc));
	analog_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
	analog_dsc.header.cf = LV_COLOR_FORMAT_ARGB8888;
	analog_dsc.header.w = ANALOG_SZ;
	analog_dsc.header.h = ANALOG_SZ;
	analog_dsc.header.stride = ANALOG_SZ * 4;
	analog_dsc.data_size = sizeof(analog_pixels);
	analog_dsc.data = (const uint8_t *)analog_pixels;

	hs_clock_c_box = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_clock_c_box);
	lv_obj_set_size(hs_clock_c_box, cfg->screen_width, LV_SIZE_CONTENT);
	lv_obj_align(hs_clock_c_box, LV_ALIGN_TOP_MID, 0, 40);
	lv_obj_set_flex_flow(hs_clock_c_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(hs_clock_c_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_row(hs_clock_c_box, 8, 0);
	lv_obj_set_clickable(hs_clock_c_box, false);

	hs_clock_c_img = lv_image_create(hs_clock_c_box);
	lv_image_set_src(hs_clock_c_img, &analog_dsc);
	lv_obj_set_clickable(hs_clock_c_img, false);

	hs_clock_c_pill = lv_obj_create(hs_clock_c_box);
	lv_obj_remove_style_all(hs_clock_c_pill);
	lv_obj_set_size(hs_clock_c_pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	style_clock_card(hs_clock_c_pill, 12, 10, 5);

	hs_clock_c_label = lv_label_create(hs_clock_c_pill);
	lv_obj_set_style_text_font(hs_clock_c_label, &font_clock_date, 0);
	lv_obj_set_style_text_color(hs_clock_c_label, lv_color_white(), 0);
	lv_obj_set_style_text_align(hs_clock_c_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_clickable(hs_clock_c_label, false);

	// --- Custom Owner / Signature Text Card ---
	hs_custom_box = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_custom_box);
	lv_obj_set_size(hs_custom_box, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_style_max_width(hs_custom_box, cfg->screen_width - 28, 0);
	style_clock_card(hs_custom_box, 12, 12, 6);
	lv_obj_align(hs_custom_box, LV_ALIGN_BOTTOM_MID, 0, -24);
	lv_obj_set_hidden(hs_custom_box, true);

	hs_custom_label = lv_label_create(hs_custom_box);
	lv_obj_set_style_max_width(hs_custom_label, cfg->screen_width - 52, 0);
	lv_label_set_long_mode(hs_custom_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_style_text_font(hs_custom_label, &font_ui_14, 0);
	lv_obj_set_style_text_color(hs_custom_label, lv_color_white(), 0);
	lv_obj_set_style_text_align(hs_custom_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_clickable(hs_custom_label, false);

	// --- Synchronized Mini Now Playing Card ---
	hs_np_pill = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_np_pill);
	lv_obj_set_size(hs_np_pill, cfg->screen_width - 24, 58);
	lv_obj_align(hs_np_pill, LV_ALIGN_BOTTOM_MID, 0, -22);
	lv_obj_set_style_bg_color(hs_np_pill, lv_color_make(16, 20, 34), 0);
	lv_obj_set_style_bg_opa(hs_np_pill, LV_OPA_70, 0);
	lv_obj_set_style_border_color(hs_np_pill, lv_color_white(), 0);
	lv_obj_set_style_border_opa(hs_np_pill, LV_OPA_30, 0);
	lv_obj_set_style_border_width(hs_np_pill, 1, 0);
	lv_obj_set_style_radius(hs_np_pill, 14, 0);
	lv_obj_set_style_pad_hor(hs_np_pill, 9, 0);
	lv_obj_set_style_pad_gap(hs_np_pill, 10, 0);
	lv_obj_set_flex_flow(hs_np_pill, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(hs_np_pill, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_clickable(hs_np_pill, true);
	lv_obj_set_event_bubble(hs_np_pill, true);
	lv_obj_add_event_cb(hs_np_pill, hs_np_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_set_hidden(hs_np_pill, true);

	hs_np_art_box = lv_obj_create(hs_np_pill);
	lv_obj_remove_style_all(hs_np_art_box);
	lv_obj_set_size(hs_np_art_box, 40, 40);
	lv_obj_set_style_radius(hs_np_art_box, 8, 0);
	lv_obj_set_style_bg_color(hs_np_art_box, lv_color_make(28, 34, 48), 0);
	lv_obj_set_style_bg_opa(hs_np_art_box, LV_OPA_COVER, 0);
	lv_obj_set_style_clip_corner(hs_np_art_box, true, 0);
	lv_obj_set_scrollable(hs_np_art_box, false);
	lv_obj_set_clickable(hs_np_art_box, false);

	hs_np_art_note = lv_image_create(hs_np_art_box);
	lv_image_set_src(hs_np_art_note, &icon_music_note);
	theme_icon_fit_scale(hs_np_art_note, &icon_music_note, 20);
	lv_obj_set_style_image_recolor(hs_np_art_note, theme()->text_secondary, 0);
	lv_obj_set_style_image_recolor_opa(hs_np_art_note, LV_OPA_COVER, 0);
	lv_obj_set_clickable(hs_np_art_note, false);
	lv_obj_center(hs_np_art_note);

	hs_np_art_img = lv_image_create(hs_np_art_box);
	lv_obj_set_size(hs_np_art_img, 40, 40);
	lv_image_set_inner_align(hs_np_art_img, LV_IMAGE_ALIGN_COVER);
	lv_obj_set_clickable(hs_np_art_img, false);
	lv_obj_set_hidden(hs_np_art_img, true);
	lv_obj_center(hs_np_art_img);

	hs_np_cd_dot = lv_obj_create(hs_np_art_box);
	lv_obj_remove_style_all(hs_np_cd_dot);
	lv_obj_set_size(hs_np_cd_dot, 10, 10);
	lv_obj_set_style_radius(hs_np_cd_dot, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(hs_np_cd_dot, lv_color_hex(0x0b0e14), 0);
	lv_obj_set_style_bg_opa(hs_np_cd_dot, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(hs_np_cd_dot, 1, 0);
	lv_obj_set_style_border_color(hs_np_cd_dot, lv_color_white(), 0);
	lv_obj_set_style_border_opa(hs_np_cd_dot, LV_OPA_60, 0);
	lv_obj_set_clickable(hs_np_cd_dot, false);
	lv_obj_set_hidden(hs_np_cd_dot, true);
	lv_obj_center(hs_np_cd_dot);

	lv_obj_t *np_text = lv_obj_create(hs_np_pill);
	lv_obj_remove_style_all(np_text);
	lv_obj_set_flex_grow(np_text, 1);
	lv_obj_set_height(np_text, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(np_text, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(np_text, 1, 0);
	lv_obj_set_clickable(np_text, false);

	hs_np_title = lv_label_create(np_text);
	lv_obj_set_width(hs_np_title, lv_pct(100));
	lv_obj_set_height(hs_np_title, lv_font_get_line_height(&font_ui_14));
	lv_obj_set_style_text_font(hs_np_title, &font_ui_14, 0);
	lv_obj_set_style_text_color(hs_np_title, lv_color_white(), 0);
	lv_obj_set_clickable(hs_np_title, false);
	scrolltext_apply(hs_np_title);

	hs_np_artist = lv_label_create(np_text);
	lv_obj_set_width(hs_np_artist, lv_pct(100));
	lv_obj_set_height(hs_np_artist, lv_font_get_line_height(&font_ui_14));
	lv_obj_set_style_text_font(hs_np_artist, &font_ui_14, 0);
	lv_obj_set_style_text_color(hs_np_artist, lv_color_make(200, 210, 230), 0);
	lv_obj_set_clickable(hs_np_artist, false);
	scrolltext_apply(hs_np_artist);

	hs_np_play_btn = lv_btn_create(hs_np_pill);
	lv_obj_remove_style_all(hs_np_play_btn);
	lv_obj_set_size(hs_np_play_btn, 36, 36);
	lv_obj_set_style_radius(hs_np_play_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_opa(hs_np_play_btn, LV_OPA_TRANSP, 0);
	lv_obj_set_style_shadow_width(hs_np_play_btn, 0, 0);
	lv_obj_set_ext_click_area(hs_np_play_btn, 6);
	lv_obj_add_event_cb(hs_np_play_btn, hs_np_play_cb, LV_EVENT_CLICKED, NULL);

	hs_np_icon = lv_image_create(hs_np_play_btn);
	lv_image_set_src(hs_np_icon, &icon_play);
	theme_icon_fit_scale(hs_np_icon, &icon_play, 18);
	lv_obj_set_style_image_recolor(hs_np_icon, lv_color_make(125, 211, 252), 0);
	lv_obj_set_style_image_recolor_opa(hs_np_icon, LV_OPA_COVER, 0);
	lv_obj_set_clickable(hs_np_icon, false);
	lv_obj_center(hs_np_icon);

	// --- Embedded Album Art / Visualizer Host ---
	hs_media_host = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_media_host);
	lv_obj_set_pos(hs_media_host, 0, 0);
	lv_obj_set_size(hs_media_host, cfg->screen_width, cfg->screen_height);
	lv_obj_set_style_bg_opa(hs_media_host, LV_OPA_TRANSP, 0);
	lv_obj_set_scrollable(hs_media_host, false);
	lv_obj_set_clickable(hs_media_host, false);
	lv_obj_set_hidden(hs_media_host, true);

	hs_cue = lv_obj_create(hs_content);
	lv_obj_remove_style_all(hs_cue);
	lv_obj_set_size(hs_cue, 58, 4);
	lv_obj_align(hs_cue, LV_ALIGN_BOTTOM_MID, 0, -7);
	lv_obj_set_style_bg_color(hs_cue, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(hs_cue, LV_OPA_60, 0);
	lv_obj_set_style_radius(hs_cue, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_clickable(hs_cue, false);

	lv_obj_add_event_cb(homescreen_screen, hs_swipe_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(homescreen_screen, hs_swipe_cb, LV_EVENT_PRESSING, NULL);
	lv_obj_add_event_cb(homescreen_screen, hs_swipe_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(homescreen_screen, hs_swipe_cb, LV_EVENT_PRESS_LOST, NULL);
	lv_obj_add_event_cb(homescreen_screen, hs_screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(homescreen_screen, hs_screen_unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);

	// --- Wake-Lock Overlay on lv_layer_top() ---
	hs_lock_overlay = lv_obj_create(lv_layer_top());
	lv_obj_remove_style_all(hs_lock_overlay);
	lv_obj_set_pos(hs_lock_overlay, 0, 0);
	lv_obj_set_size(hs_lock_overlay, cfg->screen_width, cfg->screen_height);
	lv_obj_set_style_bg_color(hs_lock_overlay, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(hs_lock_overlay, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(hs_lock_overlay, false);
	lv_obj_set_clickable(hs_lock_overlay, true);
	lv_obj_set_hidden(hs_lock_overlay, true);
	lv_obj_add_event_cb(hs_lock_overlay, hs_lock_drag_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(hs_lock_overlay, hs_lock_drag_cb, LV_EVENT_PRESSING, NULL);
	lv_obj_add_event_cb(hs_lock_overlay, hs_lock_drag_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(hs_lock_overlay, hs_lock_drag_cb, LV_EVENT_PRESS_LOST, NULL);
}

static void build_settings_screen(gui_config_t *cfg) {
	lv_obj_t *container = settingsrow_page(homescreen_settings_screen, cfg, "homescreen_title");

	settingsrow_toggle(container, "homescreen_enable", &set_enable_sw, set_enable_cb);
	set_wake_row = settingsrow_toggle(container, "homescreen_wake_lock", &set_wake_sw, set_wake_cb);
	set_dtap_sleep_row = settingsrow_toggle(container, "homescreen_double_tap_sleep", &set_dtap_sleep_sw, set_dtap_sleep_cb);

	lv_obj_t *mode_pills = NULL;
	set_mode_card = settingsrow_pills(container, "homescreen_mode", &mode_pills);
	set_mode_pills[HS_MODE_WALLPAPER] = settingsrow_pill(mode_pills, "homescreen_mode_wallpaper", HS_MODE_WALLPAPER, set_mode_pill_cb);
	set_mode_pills[HS_MODE_ALBUM] = settingsrow_pill(mode_pills, "homescreen_mode_album", HS_MODE_ALBUM, set_mode_pill_cb);
	set_mode_pills[HS_MODE_VISUALIZER] = settingsrow_pill(mode_pills, "homescreen_mode_visualizer", HS_MODE_VISUALIZER, set_mode_pill_cb);
	set_mode_pills[HS_MODE_BLACK] = settingsrow_pill(mode_pills, "homescreen_mode_black", HS_MODE_BLACK, set_mode_pill_cb);

	set_wallpaper_row = settingsrow_add(container, "homescreen_wallpaper_pick", NULL, switch_screen_cb, glassbgpage_screen);

	lv_obj_t *album_pills = NULL;
	set_album_card = settingsrow_pills(container, "screensaver_album_art", &album_pills);
	set_album_fill_pill = settingsrow_pill(album_pills, "screensaver_style_fill", SCREENSAVER_STYLE_FILL, set_album_style_cb);
	set_album_framed_pill = settingsrow_pill(album_pills, "screensaver_style_framed", SCREENSAVER_STYLE_FRAMED, set_album_style_cb);
	set_album_player_pill = settingsrow_pill(album_pills, "screensaver_style_player", SCREENSAVER_STYLE_SYNC_PLAYER, set_album_style_cb);

	lv_obj_t *viz_pills = NULL;
	set_viz_card = settingsrow_pills(container, "homescreen_viz_style", &viz_pills);
	for (size_t i = 0; i < sizeof(hs_viz_styles) / sizeof(hs_viz_styles[0]); i++) {
		set_viz_style_pills[i] = settingsrow_pill(viz_pills, hs_viz_styles[i], (int)i, set_viz_style_cb);
	}
	lv_obj_t *layer_pills = NULL;
	set_viz_layers_group = settingsrow_pills_group(set_viz_card, "screensaver_viz_layers", &layer_pills);
	for (size_t i = 0; i < sizeof(hs_viz_layers) / sizeof(hs_viz_layers[0]); i++) {
		set_viz_layer_pills[i] = settingsrow_pill(layer_pills, hs_viz_layers[i].label, (int)hs_viz_layers[i].layer, set_viz_layer_cb);
	}
	set_viz_full_row = settingsrow_toggle(container, "screensaver_viz_fullscreen", &set_viz_full_sw, set_viz_full_cb);

	set_clock_widget_row = settingsrow_toggle(container, "homescreen_clock_widget", &set_clock_widget_sw, set_clock_widget_cb);

	lv_obj_t *pills_row = NULL;
	set_clock_style_card = settingsrow_pills(container, "homescreen_clock_style", &pills_row);
	set_clock_pills[HS_CLOCK_A] = settingsrow_pill(pills_row, "homescreen_clock_a", HS_CLOCK_A, set_clock_pill_cb);
	set_clock_pills[HS_CLOCK_B] = settingsrow_pill(pills_row, "homescreen_clock_b", HS_CLOCK_B, set_clock_pill_cb);
	set_clock_pills[HS_CLOCK_C] = settingsrow_pill(pills_row, "homescreen_clock_c", HS_CLOCK_C, set_clock_pill_cb);

	lv_obj_t *pos_row = NULL;
	set_clock_pos_card = settingsrow_pills(container, "homescreen_clock_pos", &pos_row);
	set_clock_pos_pills[HS_POS_TOP] = settingsrow_pill(pos_row, "homescreen_pos_top", HS_POS_TOP, set_clock_pos_cb);
	set_clock_pos_pills[HS_POS_CENTER] = settingsrow_pill(pos_row, "homescreen_pos_center", HS_POS_CENTER, set_clock_pos_cb);
	set_clock_pos_pills[HS_POS_BOTTOM] = settingsrow_pill(pos_row, "homescreen_pos_bottom", HS_POS_BOTTOM, set_clock_pos_cb);

	lv_obj_t *align_row = NULL;
	set_clock_align_card = settingsrow_pills(container, "homescreen_clock_align", &align_row);
	set_clock_align_pills[HS_HALIGN_LEFT] = settingsrow_pill(align_row, "homescreen_align_left", HS_HALIGN_LEFT, set_clock_align_cb);
	set_clock_align_pills[HS_HALIGN_CENTER] = settingsrow_pill(align_row, "homescreen_align_center", HS_HALIGN_CENTER, set_clock_align_cb);
	set_clock_align_pills[HS_HALIGN_RIGHT] = settingsrow_pill(align_row, "homescreen_align_right", HS_HALIGN_RIGHT, set_clock_align_cb);

	set_seconds_row = settingsrow_toggle(container, "homescreen_show_seconds", &set_seconds_sw, set_seconds_cb);
	set_custom_row = settingsrow_add(container, "homescreen_custom_text", &set_custom_val, set_custom_open_cb, NULL);

	lv_obj_t *sz_row = NULL;
	set_clock_size_card = settingsrow_pills(container, "homescreen_clock_size", &sz_row);
	set_clock_size_pills[HS_SIZE_SMALL] = settingsrow_pill(sz_row, "homescreen_size_small", HS_SIZE_SMALL, set_clock_size_cb);
	set_clock_size_pills[HS_SIZE_MEDIUM] = settingsrow_pill(sz_row, "homescreen_size_medium", HS_SIZE_MEDIUM, set_clock_size_cb);
	set_clock_size_pills[HS_SIZE_LARGE] = settingsrow_pill(sz_row, "homescreen_size_large", HS_SIZE_LARGE, set_clock_size_cb);

	lv_obj_t *bg_row = NULL;
	set_clock_bg_card = settingsrow_pills(container, "homescreen_clock_bg", &bg_row);
	set_clock_bg_pills[HS_CBG_GLASS] = settingsrow_pill(bg_row, "homescreen_cbg_glass", HS_CBG_GLASS, set_clock_bg_cb);
	set_clock_bg_pills[HS_CBG_SOLID] = settingsrow_pill(bg_row, "homescreen_cbg_solid", HS_CBG_SOLID, set_clock_bg_cb);
	set_clock_bg_pills[HS_CBG_CLEAR] = settingsrow_pill(bg_row, "homescreen_cbg_clear", HS_CBG_CLEAR, set_clock_bg_cb);
	set_clock_bg_pills[HS_CBG_ACCENT] = settingsrow_pill(bg_row, "homescreen_cbg_accent", HS_CBG_ACCENT, set_clock_bg_cb);

	set_clock_font_card = settingsrow_pills(container, "homescreen_clock_font", &set_clock_font_row);
	hs_rebuild_clock_font_pills();

	set_np_row = settingsrow_toggle(container, "homescreen_mini_player", &set_np_sw, set_np_cb);

	lv_obj_t *swipe_pills = NULL;
	set_swipe_card = settingsrow_pills(container, "homescreen_player_swipe", &swipe_pills);
	set_swipe_pills[HS_PLAYER_SWIPE_OFF] = settingsrow_pill(swipe_pills, "homescreen_swipe_off", HS_PLAYER_SWIPE_OFF, set_swipe_pill_cb);
	set_swipe_pills[HS_PLAYER_SWIPE_DOWN] = settingsrow_pill(swipe_pills, "homescreen_swipe_down", HS_PLAYER_SWIPE_DOWN, set_swipe_pill_cb);
	set_swipe_pills[HS_PLAYER_SWIPE_RIGHT] = settingsrow_pill(swipe_pills, "homescreen_swipe_right", HS_PLAYER_SWIPE_RIGHT, set_swipe_pill_cb);
	set_swipe_pills[HS_PLAYER_SWIPE_LEFT] = settingsrow_pill(swipe_pills, "homescreen_swipe_left", HS_PLAYER_SWIPE_LEFT, set_swipe_pill_cb);
	set_swipe_pills[HS_PLAYER_SWIPE_UP] = settingsrow_pill(swipe_pills, "homescreen_swipe_up", HS_PLAYER_SWIPE_UP, set_swipe_pill_cb);

	set_rand_bg_row = settingsrow_toggle(container, "homescreen_random_bg", &set_rand_bg_sw, set_rand_bg_cb);

	// --- Custom signature text modal with on-screen keyboard ---
	hs_text_modal = lv_obj_create(homescreen_settings_screen);
	lv_obj_remove_style_all(hs_text_modal);
	lv_obj_set_pos(hs_text_modal, 0, 0);
	lv_obj_set_size(hs_text_modal, cfg->screen_width, cfg->screen_height);
	lv_obj_set_style_bg_color(hs_text_modal, theme()->screen_bg, 0);
	lv_obj_set_style_bg_opa(hs_text_modal, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(hs_text_modal, false);
	lv_obj_set_clickable(hs_text_modal, true);
	lv_obj_set_hidden(hs_text_modal, true);

	lv_obj_t *hdr = lv_obj_create(hs_text_modal);
	lv_obj_remove_style_all(hdr);
	lv_obj_set_pos(hdr, 12, (int)cfg->top_bar_height + 10);
	lv_obj_set_size(hdr, (int)cfg->screen_width - 24, 34);
	lv_obj_set_flex_flow(hdr, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(hdr, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *c_btn = lv_btn_create(hdr);
	lv_obj_set_size(c_btn, LV_SIZE_CONTENT, 30);
	lv_obj_set_style_radius(c_btn, 8, 0);
	lv_obj_set_style_pad_hor(c_btn, 10, 0);
	lv_obj_set_style_bg_color(c_btn, theme()->panel, 0);
	lv_obj_set_style_shadow_width(c_btn, 0, 0);
	lv_obj_add_event_cb(c_btn, hs_text_cancel_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *c_lbl = lv_label_create(c_btn);
	lv_label_set_text(c_lbl, tr("cancel"));
	lv_obj_set_style_text_font(c_lbl, &font_ui_14, 0);

	lv_obj_t *clr_btn = lv_btn_create(hdr);
	lv_obj_set_size(clr_btn, LV_SIZE_CONTENT, 30);
	lv_obj_set_style_radius(clr_btn, 8, 0);
	lv_obj_set_style_pad_hor(clr_btn, 10, 0);
	lv_obj_set_style_bg_color(clr_btn, lv_color_hex(0x991B1B), 0);
	lv_obj_set_style_shadow_width(clr_btn, 0, 0);
	lv_obj_add_event_cb(clr_btn, hs_text_clear_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *clr_lbl = lv_label_create(clr_btn);
	lv_label_set_text(clr_lbl, tr("delete"));
	lv_obj_set_style_text_font(clr_lbl, &font_ui_14, 0);

	lv_obj_t *t_hint = lv_label_create(hs_text_modal);
	lv_obj_set_pos(t_hint, 14, (int)cfg->top_bar_height + 52);
	lv_obj_set_width(t_hint, (int)cfg->screen_width - 28);
	lv_obj_set_style_text_font(t_hint, &font_ui_14, 0);
	lv_obj_set_style_text_color(t_hint, theme()->text_secondary, 0);
	lv_label_set_text(t_hint, tr("homescreen_custom_text_hint"));

	hs_text_ta = lv_textarea_create(hs_text_modal);
	lv_obj_set_pos(hs_text_ta, 14, (int)cfg->top_bar_height + 78);
	lv_obj_set_size(hs_text_ta, (int)cfg->screen_width - 28, 86);
	lv_textarea_set_max_length(hs_text_ta, 120);
	lv_obj_set_style_bg_color(hs_text_ta, theme()->panel, 0);
	lv_obj_set_style_text_color(hs_text_ta, theme()->text_primary, 0);
	lv_obj_set_style_text_font(hs_text_ta, &font_ui_16, 0);
	lv_obj_set_style_radius(hs_text_ta, 10, 0);
	keyboard_style_caret(hs_text_ta);

	int kb_h = bp_is_tempotec_v1() ? 168 : 210;
	hs_text_kb = keyboard_create(hs_text_modal, (int)cfg->screen_width, kb_h, hs_text_ta,
								 NULL, tr("homescreen_save"), hs_text_save_cb, NULL);
	if (hs_text_kb) {
		keyboard_set_visible(hs_text_kb, false);
	}

	lv_obj_add_event_cb(homescreen_settings_screen, hs_settings_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
}

void homescreen_init(gui_config_t *cfg) {
	panel_w = (int)cfg->screen_width;
	panel_h = (int)cfg->screen_height;

	hs_load_config();
	build_home_screen(cfg);
	screensaver_attach_host(hs_media_host, hs_lock_is_visible);
	build_settings_screen(cfg);

	switcher_register_home_screen(homescreen_screen, glassbg_crop_screen, homescreen_enabled);

	hs_apply_wallpaper_to_ui();
	hs_apply_clock_visibility();
	hs_update_clock(true);
	hs_update_now_playing();
	hs_refresh_settings_summary();

	lv_timer_t *hs_timer = lv_timer_create(hs_timer_cb, 1000, NULL);
	power_pause_in_standby(hs_timer);
	theme_register_refresh(hs_refresh_theme);
}
