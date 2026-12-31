#include "pomodoro.h"

#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/audio/alsa-controls.h"
#include "src/system/audio/audio.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

lv_obj_t *pomodoro_screen;

static const int PRESET_FOCUS[3] = {25, 50, 15};
static const int PRESET_BREAK[3] = {5, 10, 3};
static const char *const PRESET_KEYS[3] = {"pomodoro_25_5", "pomodoro_50_10", "pomodoro_15_3"};

static int preset_idx;
static bool running;
static bool on_break;
static int total_secs = 25 * 60;
static int remain_secs = 25 * 60;
static int completed_sessions;
static bool auto_duck = true;
static int duck_saved_vol = -1;
static int duck_restore_ticks;

static lv_obj_t *arc;
static lv_obj_t *time_lbl;
static lv_obj_t *phase_lbl;
static lv_obj_t *sessions_lbl;
static lv_obj_t *start_btn;
static lv_obj_t *start_lbl;
static lv_obj_t *duck_sw;
static lv_obj_t *preset_pills[3];
static lv_timer_t *tick_timer;

static void *chime_worker(void *unused) {
	(void)unused;
	if (audio_get_status() == AUDIO_STATUS_PLAYING || audio_external_is_active()) {
		return NULL;
	}
	if (!audio_external_begin_latency(44100, 2, 16, 46)) {
		return NULL;
	}
	const int rate = 44100;
	const int note_len = rate * 180 / 1000;
	static int16_t buf[44100 * 180 / 1000 * 2];
	static const double FREQS[2] = {523.25, 659.25};
	for (int n = 0; n < 2; n++) {
		double hz = FREQS[n];
		for (int i = 0; i < note_len; i++) {
			double t = (double)i / rate;
			double env = exp(-t * 9.0);
			if (i < 200) env *= (double)i / 200.0;
			int16_t s = (int16_t)(16000.0 * env * sin(2.0 * M_PI * hz * t));
			buf[i * 2] = s;
			buf[i * 2 + 1] = s;
		}
		audio_external_write(buf, note_len);
	}
	audio_external_end();
	return NULL;
}

static void trigger_end_alert(void) {
	if (auto_duck && audio_get_status() == AUDIO_STATUS_PLAYING) {
		if (duck_saved_vol < 0) {
			duck_saved_vol = get_volume_percent();
			int target = duck_saved_vol / 2;
			if (target < 5 && duck_saved_vol > 5) target = 5;
			set_volume_percent(target);
		}
		duck_restore_ticks = 3;
	} else {
		pthread_t th;
		if (pthread_create(&th, NULL, chime_worker, NULL) == 0) {
			pthread_detach(th);
		}
	}
	toast_plain(on_break ? "pomodoro_break_done" : "pomodoro_focus_done");
}

static void refresh_ui(void) {
	if (arc) {
		int v = total_secs > 0 ? (int)((int64_t)(total_secs - remain_secs) * 1000 / total_secs) : 0;
		lv_arc_set_value(arc, v);
		lv_obj_set_style_arc_color(arc, on_break ? lv_color_hex(0x3CB878) : theme()->accent, LV_PART_INDICATOR);
	}
	if (time_lbl) {
		lv_label_set_text_fmt(time_lbl, "%02d:%02d", remain_secs / 60, remain_secs % 60);
	}
	if (phase_lbl) {
		lv_label_set_text(phase_lbl, tr(on_break ? "pomodoro_break" : "pomodoro_focus"));
		lv_obj_set_style_text_color(phase_lbl, on_break ? lv_color_hex(0x3CB878) : theme()->accent, 0);
	}
	if (sessions_lbl) {
		char buf[64];
		snprintf(buf, sizeof(buf), "%s: %d", tr("pomodoro_sessions"), completed_sessions);
		lv_label_set_text(sessions_lbl, buf);
	}
	if (start_btn && start_lbl) {
		lv_obj_set_style_bg_color(start_btn, running ? lv_color_hex(0xE09132) : theme()->accent, 0);
		lv_label_set_text(start_lbl, tr(running ? "pomodoro_pause" : "pomodoro_start"));
		lv_obj_set_style_text_color(start_lbl, running ? lv_color_black() : theme_on_accent(), 0);
	}
	for (int i = 0; i < 3; i++) {
		if (preset_pills[i]) settingsrow_pill_active(preset_pills[i], i == preset_idx);
	}
	if (duck_sw) {
		if (auto_duck) lv_obj_add_state(duck_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(duck_sw, LV_STATE_CHECKED);
	}
}

static void load_phase(bool brk) {
	on_break = brk;
	total_secs = (brk ? PRESET_BREAK[preset_idx] : PRESET_FOCUS[preset_idx]) * 60;
	remain_secs = total_secs;
}

static void tick_cb(lv_timer_t *t) {
	(void)t;
	if (duck_restore_ticks > 0) {
		duck_restore_ticks--;
		if (duck_restore_ticks == 0 && duck_saved_vol >= 0) {
			set_volume_percent(duck_saved_vol);
			duck_saved_vol = -1;
		}
	}
	if (!running) return;
	if (remain_secs > 0) {
		remain_secs--;
	}
	if (remain_secs <= 0) {
		if (!on_break) completed_sessions++;
		trigger_end_alert();
		load_phase(!on_break);
	}
	if (lv_screen_active() == pomodoro_screen) {
		refresh_ui();
	}
}

static void start_cb(lv_event_t *e) {
	(void)e;
	running = !running;
	if (tick_timer) {
		if (running) {
			lv_timer_resume(tick_timer);
		} else {
			lv_timer_pause(tick_timer);
		}
	}
	refresh_ui();
}

static void reset_cb(lv_event_t *e) {
	(void)e;
	running = false;
	if (tick_timer) {
		lv_timer_pause(tick_timer);
	}
	load_phase(false);
	refresh_ui();
}

static void skip_cb(lv_event_t *e) {
	(void)e;
	load_phase(!on_break);
	refresh_ui();
}

static void preset_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx < 0 || idx >= 3) return;
	preset_idx = idx;
	config_set_int("pomodoro", "preset", idx);
	config_save();
	running = false;
	if (tick_timer) {
		lv_timer_pause(tick_timer);
	}
	load_phase(false);
	refresh_ui();
}

static void duck_cb(lv_event_t *e) {
	(void)e;
	auto_duck = lv_obj_has_state(duck_sw, LV_STATE_CHECKED);
	config_set_bool("pomodoro", "auto_duck", auto_duck);
	config_save();
}

static void loaded_cb(lv_event_t *e) {
	(void)e;
	refresh_ui();
}

void pomodoro_init(gui_config_t *cfg) {
	preset_idx = (int)config_get_int("pomodoro", "preset", 0);
	if (preset_idx < 0 || preset_idx >= 3) preset_idx = 0;
	auto_duck = config_get_bool("pomodoro", "auto_duck", true);
	load_phase(false);

	lv_obj_t *c = settingsrow_page(pomodoro_screen, cfg, "pomodoro");

	// Centered circular dial card
	lv_obj_t *dial_card = lv_obj_create(c);
	lv_obj_set_width(dial_card, lv_pct(100));
	lv_obj_set_height(dial_card, LV_SIZE_CONTENT);
	lv_obj_add_style(dial_card, &theme_style_card, 0);
	lv_obj_set_style_radius(dial_card, 16, 0);
	lv_obj_set_style_border_width(dial_card, 0, 0);
	lv_obj_set_style_pad_all(dial_card, 14, 0);
	lv_obj_set_style_pad_row(dial_card, 10, 0);
	lv_obj_set_flex_flow(dial_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(dial_card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_scrollable(dial_card, false);

	arc = lv_arc_create(dial_card);
	lv_obj_set_size(arc, 168, 168);
	lv_arc_set_range(arc, 0, 1000);
	lv_arc_set_bg_angles(arc, 0, 360);
	lv_arc_set_rotation(arc, 270);
	lv_arc_set_value(arc, 0);
	lv_obj_remove_style(arc, NULL, LV_PART_KNOB);
	lv_obj_set_clickable(arc, false);
	lv_obj_set_style_arc_width(arc, 10, LV_PART_MAIN);
	lv_obj_set_style_arc_color(arc, theme()->surface_pressed, LV_PART_MAIN);
	lv_obj_set_style_arc_width(arc, 10, LV_PART_INDICATOR);
	lv_obj_set_style_arc_color(arc, theme()->accent, LV_PART_INDICATOR);

	phase_lbl = lv_label_create(arc);
	lv_obj_set_style_text_font(phase_lbl, &font_ui_14, 0);
	lv_obj_align(phase_lbl, LV_ALIGN_CENTER, 0, -24);

	time_lbl = lv_label_create(arc);
	lv_obj_add_style(time_lbl, &theme_style_text, 0);
	lv_obj_set_style_text_font(time_lbl, &font_ui_36_bold, 0);
	lv_obj_align(time_lbl, LV_ALIGN_CENTER, 0, 4);

	sessions_lbl = lv_label_create(arc);
	lv_obj_add_style(sessions_lbl, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(sessions_lbl, &font_ui_14, 0);
	lv_obj_align(sessions_lbl, LV_ALIGN_CENTER, 0, 34);

	lv_obj_t *btns = lv_obj_create(dial_card);
	lv_obj_remove_style_all(btns);
	lv_obj_set_size(btns, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(btns, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_column(btns, 8, 0);

	start_btn = lv_btn_create(btns);
	lv_obj_set_flex_grow(start_btn, 2);
	lv_obj_set_height(start_btn, 40);
	lv_obj_set_style_radius(start_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(start_btn, 0, 0);
	lv_obj_add_event_cb(start_btn, start_cb, LV_EVENT_CLICKED, NULL);
	start_lbl = lv_label_create(start_btn);
	lv_obj_set_style_text_font(start_lbl, &font_ui_16, 0);
	lv_obj_center(start_lbl);

	lv_obj_t *rst = lv_btn_create(btns);
	lv_obj_set_flex_grow(rst, 1);
	lv_obj_set_height(rst, 40);
	lv_obj_set_style_radius(rst, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(rst, theme()->surface_pressed, 0);
	lv_obj_set_style_shadow_width(rst, 0, 0);
	lv_obj_add_event_cb(rst, reset_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *rl = lv_label_create(rst);
	lv_label_set_text(rl, tr("pomodoro_reset"));
	lv_obj_add_style(rl, &theme_style_text, 0);
	lv_obj_set_style_text_font(rl, &font_ui_14, 0);
	lv_obj_center(rl);

	lv_obj_t *skp = lv_btn_create(btns);
	lv_obj_set_flex_grow(skp, 1);
	lv_obj_set_height(skp, 40);
	lv_obj_set_style_radius(skp, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(skp, theme()->surface_pressed, 0);
	lv_obj_set_style_shadow_width(skp, 0, 0);
	lv_obj_add_event_cb(skp, skip_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *sl = lv_label_create(skp);
	lv_label_set_text(sl, tr("pomodoro_skip"));
	lv_obj_add_style(sl, &theme_style_text, 0);
	lv_obj_set_style_text_font(sl, &font_ui_14, 0);
	lv_obj_center(sl);

	// Presets
	lv_obj_t *pr = NULL;
	settingsrow_pills(c, "pomodoro_presets", &pr);
	for (int i = 0; i < 3; i++) {
		preset_pills[i] = settingsrow_pill(pr, PRESET_KEYS[i], i, preset_cb);
	}

	settingsrow_toggle(c, "pomodoro_auto_duck", &duck_sw, duck_cb);

	refresh_ui();
	theme_register_refresh(refresh_ui);
	lv_obj_add_event_cb(pomodoro_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_attach_back_gesture(pomodoro_screen);

	tick_timer = lv_timer_create(tick_cb, 1000, NULL);
	lv_timer_pause(tick_timer);
}
