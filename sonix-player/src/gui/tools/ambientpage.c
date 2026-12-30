#include "ambientpage.h"

#include <stdint.h>
#include <stdio.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/audio/ambient.h"
#include "src/system/core/lang.h"

lv_obj_t *ambientpage_screen;

static const char *const KIND_KEYS[AMBIENT_COUNT] = {
	"ambient_white", "ambient_pink", "ambient_brown", "ambient_rain", "ambient_campfire",
};
static const int TIMER_MINS[4] = {0, 15, 30, 60};
static const char *const TIMER_KEYS[4] = {
	"ambient_timer_off", "ambient_timer_15", "ambient_timer_30", "ambient_timer_60",
};

static lv_obj_t *kind_pills[AMBIENT_COUNT];
static lv_obj_t *timer_pills[4];
static lv_obj_t *play_btn;
static lv_obj_t *play_lbl;
static lv_obj_t *status_lbl;
static lv_obj_t *gain_val;
static lv_obj_t *gain_slider;
static lv_timer_t *poll_timer;

static void refresh_ui(void) {
	bool running = ambient_running();
	ambient_kind_t cur_k = ambient_kind();
	for (int i = 0; i < AMBIENT_COUNT; i++) {
		if (kind_pills[i]) settingsrow_pill_active(kind_pills[i], i == (int)cur_k);
	}
	int cur_t = ambient_timer_mins();
	for (int i = 0; i < 4; i++) {
		if (timer_pills[i]) settingsrow_pill_active(timer_pills[i], TIMER_MINS[i] == cur_t);
	}
	if (play_btn && play_lbl) {
		lv_obj_set_style_bg_color(play_btn, running ? lv_color_hex(0xE05252) : theme()->accent, 0);
		lv_label_set_text(play_lbl, tr(running ? "ambient_stop" : "ambient_start"));
		lv_obj_set_style_text_color(play_lbl, running ? lv_color_white() : theme_on_accent(), 0);
	}
	if (status_lbl) {
		int rem = ambient_remaining_secs();
		if (running && rem > 0) {
			char buf[64];
			snprintf(buf, sizeof(buf), "%s · %02d:%02d", tr(KIND_KEYS[cur_k]), rem / 60, rem % 60);
			lv_label_set_text(status_lbl, buf);
		} else if (running) {
			lv_label_set_text(status_lbl, tr(KIND_KEYS[cur_k]));
		} else {
			lv_label_set_text(status_lbl, tr("ambient_ready"));
		}
	}
	if (gain_val && gain_slider) {
		int g = ambient_gain_pct();
		lv_label_set_text_fmt(gain_val, "%d%%", g);
		lv_slider_set_value(gain_slider, g, LV_ANIM_OFF);
	}
}

static void kind_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	ambient_kind_t k = (ambient_kind_t)(intptr_t)lv_event_get_user_data(e);
	ambient_set_kind(k);
	refresh_ui();
}

static void timer_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int mins = (int)(intptr_t)lv_event_get_user_data(e);
	ambient_set_timer_mins(mins);
	refresh_ui();
}

static void play_cb(lv_event_t *e) {
	(void)e;
	if (ambient_running()) {
		ambient_stop();
	} else {
		if (!ambient_start(ambient_kind())) {
			toast_error("ambient_start_failed");
		}
	}
	refresh_ui();
}

static void gain_cb(lv_event_t *e) {
	(void)e;
	int g = (int)lv_slider_get_value(gain_slider);
	ambient_set_gain_pct(g);
	if (gain_val) lv_label_set_text_fmt(gain_val, "%d%%", g);
}

static void poll_cb(lv_timer_t *t) {
	(void)t;
	refresh_ui();
}

static void loaded_cb(lv_event_t *e) {
	(void)e;
	refresh_ui();
	if (poll_timer) lv_timer_resume(poll_timer);
}

static void unloaded_cb(lv_event_t *e) {
	(void)e;
	if (poll_timer) lv_timer_pause(poll_timer);
}

void ambientpage_init(gui_config_t *cfg) {
	lv_obj_t *c = settingsrow_page(ambientpage_screen, cfg, "ambient");

	// Status banner + Start/Stop CTA
	lv_obj_t *hero = lv_obj_create(c);
	lv_obj_set_width(hero, lv_pct(100));
	lv_obj_set_height(hero, LV_SIZE_CONTENT);
	lv_obj_add_style(hero, &theme_style_card, 0);
	lv_obj_set_style_radius(hero, 14, 0);
	lv_obj_set_style_border_width(hero, 0, 0);
	lv_obj_set_style_pad_all(hero, 16, 0);
	lv_obj_set_style_pad_row(hero, 12, 0);
	lv_obj_set_flex_flow(hero, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(hero, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_scrollable(hero, false);

	status_lbl = lv_label_create(hero);
	lv_label_set_text(status_lbl, tr("ambient_ready"));
	lv_obj_add_style(status_lbl, &theme_style_text, 0);
	lv_obj_set_style_text_font(status_lbl, &font_ui_20, 0);
	lv_obj_set_style_text_align(status_lbl, LV_TEXT_ALIGN_CENTER, 0);

	play_btn = lv_btn_create(hero);
	lv_obj_set_size(play_btn, 180, 44);
	lv_obj_set_style_radius(play_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(play_btn, 0, 0);
	lv_obj_set_style_border_width(play_btn, 0, 0);
	lv_obj_add_event_cb(play_btn, play_cb, LV_EVENT_CLICKED, NULL);
	play_lbl = lv_label_create(play_btn);
	lv_obj_set_style_text_font(play_lbl, &font_ui_18, 0);
	lv_obj_center(play_lbl);

	// Soundscape pills
	lv_obj_t *kp = NULL;
	settingsrow_pills(c, "ambient_soundscape", &kp);
	for (int i = 0; i < AMBIENT_COUNT; i++) {
		kind_pills[i] = settingsrow_pill(kp, KIND_KEYS[i], i, kind_cb);
	}

	// Sleep timer pills
	lv_obj_t *tp = NULL;
	settingsrow_pills(c, "ambient_sleep_timer", &tp);
	for (int i = 0; i < 4; i++) {
		timer_pills[i] = settingsrow_pill(tp, TIMER_KEYS[i], TIMER_MINS[i], timer_cb);
	}

	// Output level slider
	settingsrow_slider(c, "ambient_level", 100, &gain_val, &gain_slider, gain_cb);
	lv_slider_set_range(gain_slider, 10, 100);
	lv_slider_set_value(gain_slider, ambient_gain_pct(), LV_ANIM_OFF);

	lv_obj_t *note = lv_label_create(c);
	lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(note, lv_pct(100));
	lv_obj_add_style(note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(note, &font_ui_14, 0);
	lv_label_set_text(note, tr("ambient_note"));

	poll_timer = lv_timer_create(poll_cb, 1000, NULL);
	lv_timer_pause(poll_timer);

	refresh_ui();
	theme_register_refresh(refresh_ui);
	lv_obj_add_event_cb(ambientpage_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(ambientpage_screen, unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
	switcher_attach_back_gesture(ambientpage_screen);
}
