#include "opmodepage.h"

#include <stdint.h>
#include <stdio.h>

#include "src/gui/board_profile.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/core/lang.h"
#include "src/system/device/opmode.h"

lv_obj_t *opmodepage_screen;

static lv_obj_t *mode_cards[OPMODE_COUNT];
static lv_obj_t *mode_badges[OPMODE_COUNT];
static lv_obj_t *mode_titles[OPMODE_COUNT];
static lv_obj_t *mode_descs[OPMODE_COUNT];
static const int SLEEP_CHOICES[] = {0, 15, 30, 45, 60, 90, 120};
#define SLEEP_CHOICE_COUNT 7
static lv_obj_t *sleep_pills[SLEEP_CHOICE_COUNT];
static lv_obj_t *sleep_hdr;

static void refresh_sleep_pills(void) {
	int cur = opmode_sleep_minutes();
	if (sleep_hdr) {
		lv_label_set_text(sleep_hdr, tr("opmode_sleep_timer"));
	}
	for (int i = 0; i < SLEEP_CHOICE_COUNT; i++) {
		if (!sleep_pills[i]) continue;
		settingsrow_pill_active(sleep_pills[i], SLEEP_CHOICES[i] == cur);
		lv_obj_t *lbl = lv_obj_get_child(sleep_pills[i], 0);
		if (lbl && SLEEP_CHOICES[i] == 0) {
			lv_label_set_text(lbl, tr("opmode_sleep_off"));
		}
	}
}

static void sleep_pill_cb(lv_event_t *e) {
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx < 0 || idx >= SLEEP_CHOICE_COUNT) return;
	opmode_set_sleep_minutes(SLEEP_CHOICES[idx]);
	refresh_sleep_pills();
}

static void refresh_cards(void) {
	opmode_t active = opmode_get();
	for (int i = 0; i < OPMODE_COUNT; i++) {
		bool is_active = ((opmode_t)i == active);
		if (mode_titles[i]) {
			lv_label_set_text(mode_titles[i], tr(opmode_name_key((opmode_t)i)));
		}
		if (mode_descs[i]) {
			lv_label_set_text(mode_descs[i], tr(opmode_desc_key((opmode_t)i)));
		}
		if (mode_badges[i]) {
			lv_label_set_text(mode_badges[i], is_active ? tr("opmode_active") : "");
			lv_obj_set_style_text_color(mode_badges[i], theme()->accent, 0);
			lv_obj_set_hidden(mode_badges[i], !is_active);
		}
		if (mode_cards[i]) {
			lv_obj_set_style_border_width(mode_cards[i], is_active ? 2 : 0, 0);
			lv_obj_set_style_border_color(mode_cards[i], theme()->accent, 0);
		}
	}
	refresh_sleep_pills();
}

void opmodepage_refresh(void) {
	refresh_cards();
}

static void mode_card_cb(lv_event_t *e) {
	opmode_t mode = (opmode_t)(intptr_t)lv_event_get_user_data(e);
	if (mode == opmode_get()) {
		return;
	}
	opmode_set(mode);
	refresh_cards();
	if (mode != OPMODE_DAC_ONLY) {
		char buf[128];
		snprintf(buf, sizeof(buf), "%s: %s", tr("opmode_switched"), tr(opmode_name_key(mode)));
		toast_success(buf);
	}
}

static void loaded_cb(lv_event_t *e) {
	(void)e;
	refresh_cards();
}

void opmodepage_init(gui_config_t *cfg) {
	lv_obj_t *container = settingsrow_page(opmodepage_screen, cfg, "opmode_title");
	lv_obj_set_style_pad_row(container, bp_pick(8, 12), 0);

	for (int i = 0; i < OPMODE_COUNT; i++) {
		lv_obj_t *card = lv_obj_create(container);
		lv_obj_set_width(card, lv_pct(100));
		lv_obj_set_height(card, LV_SIZE_CONTENT);
		lv_obj_add_style(card, &theme_style_card, 0);
		lv_obj_add_style(card, &theme_style_card_pressed, LV_STATE_PRESSED);
		lv_obj_set_style_radius(card, bp_pick(bp_tile_radius(), 12), 0);
		lv_obj_set_style_shadow_width(card, 0, 0);
		lv_obj_set_style_pad_all(card, bp_pick(10, 14), 0);
		lv_obj_set_style_pad_row(card, bp_pick(4, 6), 0);
		lv_obj_set_scrollable(card, false);
		lv_obj_set_clickable(card, true);
		lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
		lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
		lv_obj_add_event_cb(card, mode_card_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *head = lv_obj_create(card);
		lv_obj_remove_style_all(head);
		lv_obj_set_width(head, lv_pct(100));
		lv_obj_set_height(head, LV_SIZE_CONTENT);
		lv_obj_set_flex_flow(head, LV_FLEX_FLOW_ROW);
		lv_obj_set_flex_align(head, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
		lv_obj_set_clickable(head, false);

		lv_obj_t *title = lv_label_create(head);
		lv_label_set_text(title, tr(opmode_name_key((opmode_t)i)));
		lv_obj_add_style(title, &theme_style_text, 0);
		lv_obj_set_style_text_font(title, bp_is_tempotec_v1() ? &font_ui_18 : &font_ui_22, 0);
		lv_obj_set_flex_grow(title, 1);
		lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);

		lv_obj_t *badge = lv_label_create(head);
		lv_label_set_text(badge, "");
		lv_obj_set_style_text_font(badge, &font_ui_14, 0);
		lv_obj_set_style_text_color(badge, theme()->accent, 0);

		lv_obj_t *desc = lv_label_create(card);
		lv_label_set_text(desc, tr(opmode_desc_key((opmode_t)i)));
		lv_label_set_long_mode(desc, LV_LABEL_LONG_WRAP);
		lv_obj_set_width(desc, lv_pct(100));
		lv_obj_add_style(desc, &theme_style_text_dim, 0);
		lv_obj_set_style_text_font(desc, bp_is_tempotec_v1() ? &font_ui_14 : &font_ui_18, 0);

		mode_cards[i] = card;
		mode_titles[i] = title;
		mode_badges[i] = badge;
		mode_descs[i] = desc;
	}

	// Configurable auto-stop timer card for Streaming Sleep & Focus & Sleep modes.
	{
		lv_obj_t *scard = lv_obj_create(container);
		lv_obj_set_width(scard, lv_pct(100));
		lv_obj_set_height(scard, LV_SIZE_CONTENT);
		lv_obj_add_style(scard, &theme_style_card, 0);
		lv_obj_set_style_radius(scard, bp_pick(bp_tile_radius(), 12), 0);
		lv_obj_set_style_border_width(scard, 0, 0);
		lv_obj_set_style_shadow_width(scard, 0, 0);
		lv_obj_set_style_pad_all(scard, bp_pick(10, 14), 0);
		lv_obj_set_style_pad_row(scard, 8, 0);
		lv_obj_set_scrollable(scard, false);
		lv_obj_set_flex_flow(scard, LV_FLEX_FLOW_COLUMN);
		lv_obj_set_flex_align(scard, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

		sleep_hdr = lv_label_create(scard);
		lv_label_set_text(sleep_hdr, tr("opmode_sleep_timer"));
		lv_obj_add_style(sleep_hdr, &theme_style_text, 0);
		lv_obj_set_style_text_font(sleep_hdr, bp_is_tempotec_v1() ? &font_ui_16 : &font_ui_18, 0);

		lv_obj_t *wrap = lv_obj_create(scard);
		lv_obj_remove_style_all(wrap);
		lv_obj_set_width(wrap, lv_pct(100));
		lv_obj_set_height(wrap, LV_SIZE_CONTENT);
		lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_ROW_WRAP);
		lv_obj_set_style_pad_gap(wrap, 6, 0);
		lv_obj_set_scrollable(wrap, false);

		for (int i = 0; i < SLEEP_CHOICE_COUNT; i++) {
			char txt[16];
			if (SLEEP_CHOICES[i] == 0) {
				snprintf(txt, sizeof(txt), "%s", tr("opmode_sleep_off"));
			} else {
				snprintf(txt, sizeof(txt), "%dm", SLEEP_CHOICES[i]);
			}
			lv_obj_t *pill = settingsrow_pill(wrap, txt, i, sleep_pill_cb);
			lv_obj_set_flex_grow(pill, 0);
			lv_obj_set_width(pill, LV_SIZE_CONTENT);
			lv_obj_set_height(pill, bp_pick(30, 38));
			lv_obj_set_style_pad_hor(pill, bp_pick(10, 14), 0);
			lv_obj_t *lbl = lv_obj_get_child(pill, 0);
			if (lbl) {
				lv_label_set_text(lbl, txt);
				lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
			}
			sleep_pills[i] = pill;
		}
	}

	refresh_cards();
	theme_register_refresh(refresh_cards);
	lv_obj_add_event_cb(opmodepage_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_attach_back_gesture(opmodepage_screen);
}
