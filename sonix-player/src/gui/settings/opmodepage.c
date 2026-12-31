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

	refresh_cards();
	theme_register_refresh(refresh_cards);
	lv_obj_add_event_cb(opmodepage_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_attach_back_gesture(opmodepage_screen);
}
