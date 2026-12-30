#include "j2mesettings.h"

#include <stdint.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/lang.h"
#include "src/system/j2me/j2me.h"

lv_obj_t *j2mesettings_screen;

static lv_obj_t *mode_pills[J2ME_KEYPAD_MODE_COUNT];
static lv_obj_t *vpad_pills[4];
static lv_obj_t *opa_pills[4];
static lv_obj_t *scr_pills[4];
static lv_obj_t *hw_vals[J2ME_HW_SLOT_COUNT];

static const char *const MODE_LABELS[4] = {
	"j2me_mode_t9", "j2me_mode_dpad_soft", "j2me_mode_minimal", "j2me_mode_hw_only",
};
static const char *const VPAD_LABELS[4] = {"D-Pad", "Softkeys", "OK / Fire", "0-9 * #"};
static const char *const OPA_LABELS[4] = {"100%", "70%", "45%", "25%"};
static const char *const SCR_LABELS[4] = {"Fit 240x320", "Full 320x480", "1:1", "Land 90\xC2\xB0"};

static void style_pill(lv_obj_t *btn, bool on) {
	if (!btn) return;
	lv_obj_set_style_bg_color(btn, on ? theme()->accent : theme()->surface_pressed, 0);
	lv_obj_t *lbl = lv_obj_get_child(btn, 0);
	if (lbl) lv_obj_set_style_text_color(lbl, on ? theme_on_accent() : theme()->text_primary, 0);
}

static void refresh_all(void) {
	int mode = j2me_keypad_mode();
	for (int i = 0; i < 4; i++) style_pill(mode_pills[i], i == mode);

	int mask = j2me_vpad_mask();
	for (int i = 0; i < 4; i++) style_pill(vpad_pills[i], (mask & (1 << i)) != 0);

	int opa = j2me_vpad_opacity_idx();
	for (int i = 0; i < 4; i++) style_pill(opa_pills[i], i == opa);

	int sm = j2me_screen_mode();
	for (int i = 0; i < 4; i++) style_pill(scr_pills[i], i == sm);

	for (int i = 0; i < J2ME_HW_SLOT_COUNT; i++) {
		if (hw_vals[i]) {
			lv_label_set_text(hw_vals[i], j2me_hw_action_name(j2me_hw_get((j2me_hw_slot_t)i)));
		}
	}
}

static void mode_cb(lv_event_t *e) {
	j2me_set_keypad_mode((int)(intptr_t)lv_event_get_user_data(e));
	refresh_all();
}

static void vpad_cb(lv_event_t *e) {
	int bit = (int)(intptr_t)lv_event_get_user_data(e);
	j2me_set_vpad_mask(j2me_vpad_mask() ^ (1 << bit));
	refresh_all();
}

static void opa_cb(lv_event_t *e) {
	j2me_set_vpad_opacity_idx((int)(intptr_t)lv_event_get_user_data(e));
	refresh_all();
}

static void scr_cb(lv_event_t *e) {
	j2me_set_screen_mode((int)(intptr_t)lv_event_get_user_data(e));
	refresh_all();
}

static void hw_cb(lv_event_t *e) {
	j2me_hw_slot_t slot = (j2me_hw_slot_t)(intptr_t)lv_event_get_user_data(e);
	j2me_hw_action_t next = (j2me_hw_action_t)(((int)j2me_hw_get(slot) + 1) % J2ME_ACT_COUNT);
	j2me_hw_set(slot, next);
	refresh_all();
}

static lv_obj_t *make_card(lv_obj_t *parent, const char *title_key, lv_obj_t **out_card) {
	lv_obj_t *card = lv_obj_create(parent);
	lv_obj_set_width(card, lv_pct(100));
	lv_obj_set_height(card, LV_SIZE_CONTENT);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, 12, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, 12, 0);
	lv_obj_set_style_pad_row(card, 8, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	if (out_card) *out_card = card;

	lv_obj_t *t = lv_label_create(card);
	lv_label_set_text(t, tr(title_key));
	lv_obj_add_style(t, &theme_style_text, 0);
	lv_obj_set_style_text_font(t, &font_ui_18, 0);

	lv_obj_t *row = lv_obj_create(card);
	lv_obj_set_width(row, lv_pct(100));
	lv_obj_set_height(row, LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(row, 0, 0);
	lv_obj_set_style_border_width(row, 0, 0);
	lv_obj_set_style_pad_all(row, 0, 0);
	lv_obj_set_style_pad_column(row, 6, 0);
	lv_obj_set_style_pad_row(row, 6, 0);
	lv_obj_set_scrollable(row, false);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW_WRAP);
	return row;
}

static lv_obj_t *make_pill(lv_obj_t *parent, const char *txt, bool translate, lv_event_cb_t cb, int val) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_size(btn, LV_SIZE_CONTENT, 34);
	lv_obj_set_style_pad_hor(btn, 10, 0);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, (void *)(intptr_t)val);

	lv_obj_t *l = lv_label_create(btn);
	lv_label_set_text(l, translate ? tr(txt) : txt);
	lv_obj_set_style_text_font(l, &font_ui_14, 0);
	lv_obj_center(l);
	return btn;
}

static void loaded_cb(lv_event_t *e) {
	(void)e;
	refresh_all();
}

void j2mesettings_init(gui_config_t *cfg) {
	j2mesettings_screen = lv_obj_create(NULL);
	lv_obj_t *c = settingsrow_page(j2mesettings_screen, cfg, "j2me_settings");

	lv_obj_t *mr = make_card(c, "j2me_keypad_mode", NULL);
	for (int i = 0; i < 4; i++) mode_pills[i] = make_pill(mr, MODE_LABELS[i], true, mode_cb, i);

	lv_obj_t *vr = make_card(c, "j2me_virtual_groups", NULL);
	for (int i = 0; i < 4; i++) vpad_pills[i] = make_pill(vr, VPAD_LABELS[i], false, vpad_cb, i);

	lv_obj_t *opr = make_card(c, "j2me_vpad_opacity", NULL);
	for (int i = 0; i < 4; i++) opa_pills[i] = make_pill(opr, OPA_LABELS[i], false, opa_cb, i);

	lv_obj_t *sr = make_card(c, "j2me_screen_mode", NULL);
	for (int i = 0; i < 4; i++) scr_pills[i] = make_pill(sr, SCR_LABELS[i], false, scr_cb, i);

	lv_obj_t *hw_card = NULL;
	(void)make_card(c, "j2me_hw_mapping", &hw_card);
	for (int i = 0; i < J2ME_HW_SLOT_COUNT; i++) {
		lv_obj_t *row = lv_btn_create(hw_card);
		lv_obj_set_width(row, lv_pct(100));
		lv_obj_set_height(row, 38);
		lv_obj_add_style(row, &theme_style_card, 0);
		lv_obj_add_style(row, &theme_style_card_pressed, LV_STATE_PRESSED);
		lv_obj_set_style_bg_color(row, theme()->surface_pressed, 0);
		lv_obj_set_style_radius(row, 8, 0);
		lv_obj_set_style_border_width(row, 0, 0);
		lv_obj_set_style_shadow_width(row, 0, 0);
		lv_obj_set_style_pad_hor(row, 12, 0);
		lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
		lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
		lv_obj_add_event_cb(row, hw_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *kl = lv_label_create(row);
		lv_label_set_text(kl, j2me_hw_slot_name((j2me_hw_slot_t)i));
		lv_obj_add_style(kl, &theme_style_text, 0);
		lv_obj_set_style_text_font(kl, &font_ui_16, 0);

		lv_obj_t *vl = lv_label_create(row);
		lv_label_set_text(vl, j2me_hw_action_name(j2me_hw_get((j2me_hw_slot_t)i)));
		lv_obj_set_style_text_color(vl, theme()->accent, 0);
		lv_obj_set_style_text_font(vl, &font_ui_16, 0);
		hw_vals[i] = vl;
	}

	lv_obj_t *note = lv_label_create(c);
	lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(note, lv_pct(100));
	lv_obj_add_style(note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(note, &font_ui_14, 0);
	lv_label_set_text(note, tr("j2me_runtime_note"));

	refresh_all();
	theme_register_refresh(refresh_all);
	lv_obj_add_event_cb(j2mesettings_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_attach_back_gesture(j2mesettings_screen);
}
