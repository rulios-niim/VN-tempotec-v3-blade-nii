#include "eqoutputpage.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/gui/audio/eqpage.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/audio/autoeq_out.h"
#include "src/system/audio/eq.h"
#include "src/system/core/lang.h"
#include "src/system/device/power.h"

lv_obj_t *eqoutputpage_screen;

#define MAX_CHOICES 48
#define SPEC_LEN 96

static char choice_specs[MAX_CHOICES][SPEC_LEN];
static char choice_labels[MAX_CHOICES][SPEC_LEN];
static int choice_count;

static lv_obj_t *enable_sw;
static lv_obj_t *active_lbl;
static lv_obj_t *slot_vals[AUTOEQ_OUT_COUNT];
static lv_timer_t *poll_timer;

static const char *const SLOT_TITLE_KEYS[AUTOEQ_OUT_COUNT] = {
	"output_eq_35mm", "output_eq_44mm", "output_eq_bt", "output_eq_usb",
};

static bool add_geq_cb(const char *name, void *user) {
	(void)user;
	if (choice_count >= MAX_CHOICES) return false;
	snprintf(choice_specs[choice_count], SPEC_LEN, "geq:%s", name);
	snprintf(choice_labels[choice_count], SPEC_LEN, "GEQ: %s", name);
	choice_count++;
	return true;
}

static bool add_peq_cb(const char *name, void *user) {
	(void)user;
	if (choice_count >= MAX_CHOICES) return false;
	snprintf(choice_specs[choice_count], SPEC_LEN, "peq:%s", name);
	snprintf(choice_labels[choice_count], SPEC_LEN, "PEQ: %s", name);
	choice_count++;
	return true;
}

static bool add_mseb_cb(const char *name, void *user) {
	(void)user;
	if (choice_count >= MAX_CHOICES) return false;
	snprintf(choice_specs[choice_count], SPEC_LEN, "mseb:%s", name);
	snprintf(choice_labels[choice_count], SPEC_LEN, "MSEB: %s", name);
	choice_count++;
	return true;
}

static void rebuild_choices(void) {
	choice_count = 0;
	choice_specs[choice_count][0] = '\0';
	snprintf(choice_labels[choice_count], SPEC_LEN, "%s", tr("output_eq_keep"));
	choice_count++;

	snprintf(choice_specs[choice_count], SPEC_LEN, "flat");
	snprintf(choice_labels[choice_count], SPEC_LEN, "%s", tr("output_eq_flat"));
	choice_count++;

	for (int i = 0; i < EQ_DEFAULT_PRESET_COUNT && choice_count < MAX_CHOICES; i++) {
		snprintf(choice_specs[choice_count], SPEC_LEN, "def:%s", EQ_DEFAULT_PRESETS[i].name);
		snprintf(choice_labels[choice_count], SPEC_LEN, "%s", EQ_DEFAULT_PRESETS[i].name);
		choice_count++;
	}
	eq_preset_for_each(add_geq_cb, NULL);
	peq_preset_for_each(add_peq_cb, NULL);
	mseb_preset_for_each(add_mseb_cb, NULL);
}

static const char *label_for_spec(const char *spec) {
	if (!spec || !spec[0]) return tr("output_eq_keep");
	for (int i = 0; i < choice_count; i++) {
		if (strcmp(choice_specs[i], spec) == 0) return choice_labels[i];
	}
	return spec;
}

static void refresh_ui(void) {
	if (enable_sw) {
		if (autoeq_out_enabled()) lv_obj_add_state(enable_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(enable_sw, LV_STATE_CHECKED);
	}
	if (active_lbl) {
		autoeq_out_slot_t cur = autoeq_out_current();
		char buf[128];
		snprintf(buf, sizeof(buf), "%s: %s", tr("output_eq_active"), tr(SLOT_TITLE_KEYS[cur]));
		lv_label_set_text(active_lbl, buf);
	}
	for (int i = 0; i < AUTOEQ_OUT_COUNT; i++) {
		if (slot_vals[i]) {
			lv_label_set_text(slot_vals[i], label_for_spec(autoeq_out_get_binding((autoeq_out_slot_t)i)));
			lv_obj_set_style_text_color(slot_vals[i], theme()->accent, 0);
		}
	}
}

static void toggle_cb(lv_event_t *e) {
	(void)e;
	autoeq_out_set_enabled(lv_obj_has_state(enable_sw, LV_STATE_CHECKED));
	refresh_ui();
	eqpage_refresh();
}

static void slot_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	autoeq_out_slot_t slot = (autoeq_out_slot_t)(intptr_t)lv_event_get_user_data(e);
	rebuild_choices();
	const char *cur = autoeq_out_get_binding(slot);
	int idx = 0;
	for (int i = 0; i < choice_count; i++) {
		if (strcmp(choice_specs[i], cur) == 0) {
			idx = i;
			break;
		}
	}
	int next = (idx + 1) % choice_count;
	autoeq_out_set_binding(slot, choice_specs[next]);
	if (autoeq_out_enabled() && autoeq_out_current() == slot) {
		autoeq_out_apply(slot);
	}
	refresh_ui();
	eqpage_refresh();
}

static void poll_cb(lv_timer_t *t) {
	(void)t;
	if (autoeq_out_poll()) {
		toast_plain("output_eq_switched");
		eqpage_refresh();
		if (lv_screen_active() == eqoutputpage_screen) {
			refresh_ui();
		}
	} else if (lv_screen_active() == eqoutputpage_screen) {
		refresh_ui();
	}
}

static void loaded_cb(lv_event_t *e) {
	(void)e;
	rebuild_choices();
	refresh_ui();
}

void eqoutputpage_init(gui_config_t *cfg) {
	lv_obj_t *c = settingsrow_page(eqoutputpage_screen, cfg, "musicsettings_output_eq");

	settingsrow_toggle(c, "output_eq_enable", &enable_sw, toggle_cb);

	active_lbl = lv_label_create(c);
	lv_obj_set_width(active_lbl, lv_pct(100));
	lv_obj_add_style(active_lbl, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(active_lbl, &font_ui_16, 0);
	lv_obj_set_style_pad_hor(active_lbl, 4, 0);

	for (int i = 0; i < AUTOEQ_OUT_COUNT; i++) {
		settingsrow_add(c, SLOT_TITLE_KEYS[i], &slot_vals[i], slot_cb, (void *)(intptr_t)i);
	}

	lv_obj_t *note = lv_label_create(c);
	lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(note, lv_pct(100));
	lv_obj_add_style(note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(note, &font_ui_14, 0);
	lv_label_set_text(note, tr("output_eq_note"));

	rebuild_choices();
	refresh_ui();
	theme_register_refresh(refresh_ui);
	lv_obj_add_event_cb(eqoutputpage_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_attach_back_gesture(eqoutputpage_screen);

	poll_timer = lv_timer_create(poll_cb, 1000, NULL);
	power_slow_in_standby(poll_timer, 3000);
}
