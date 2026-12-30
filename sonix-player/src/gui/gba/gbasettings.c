#include "gbasettings.h"

#include <stdint.h>
#include <stdio.h>

#include "lvgl/lvgl.h"

#include "src/gui/fonts/fonts.h"
#include "src/gui/gba/gbaplay.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"
#include "src/system/gba/gba.h"

lv_obj_t *gbasettings_screen;

static lv_obj_t *mute_switch;
static lv_obj_t *hide_mapped_switch;
static lv_obj_t *cc_switch;
static lv_obj_t *lcd_grid_switch;

static lv_obj_t *orient_pills[3];
static lv_obj_t *size_pills[5];
static lv_obj_t *size_card;
static lv_obj_t *yoff_card;
static lv_obj_t *yoff_pills[3];
static lv_obj_t *bscale_pills[4];
static lv_obj_t *bopa_pills[5];
static lv_obj_t *fskip_pills[3];
static lv_obj_t *bios_pills[2];
static lv_obj_t *vbtn_pills[6];
static lv_obj_t *hw_val_labels[GBA_HW_SLOT_COUNT];

static const char *const VBTN_LABELS[6] = {"D-Pad", "A", "B", "L", "R", "Start/Sel"};

static const char *const ORIENT_LABELS[3] = {"gba_orient_portrait", "gba_orient_l90", "gba_orient_l270"};
static const char *const P_SIZE_LABELS[5] = {"240×160", "320×213", "320×246", "320×280", "320×340"};
static const char *const L_SIZE_LABELS[3] = {"384×256", "432×288", "480×320 (2×)"};
static const int YOFF_VALS[3] = {0, 20, 40};
static const char *const YOFF_LABELS[3] = {"gba_pos_top", "gba_pos_mid", "gba_pos_low"};
static const int BSCALE_VALS[4] = {85, 100, 115, 130};
static const char *const BSCALE_LABELS[4] = {"85%", "100%", "115%", "130%"};
static const char *const BOPA_LABELS[5] = {"100%", "70%", "45%", "25%", "gba_hidden"};
static const char *const FSKIP_LABELS[3] = {"gba_off", "1", "2"};
static const char *const BIOS_LABELS[2] = {"gba_bios_auto", "gba_bios_builtin"};
static const char *const PRESET_LABELS[3] = {"gba_preset_std", "gba_preset_big", "gba_preset_land"};

static const char *const HW_SLOT_NAMES[GBA_HW_SLOT_COUNT] = {
	"Vol +", "Vol -", "Prev", "Play", "Next",
};

static const char *hw_action_name(gba_hw_action_t a) {
	switch (a) {
	case GBA_HW_SYSTEM: return tr("gba_act_system");
	case GBA_HW_L:      return "L";
	case GBA_HW_R:      return "R";
	case GBA_HW_A:      return "A";
	case GBA_HW_B:      return "B";
	case GBA_HW_START:  return "Start";
	case GBA_HW_SELECT: return "Select";
	case GBA_HW_MENU:   return "Menu";
	case GBA_HW_FF:     return "FF 2×";
	default:            return "-";
	}
}

static void style_pill(lv_obj_t *btn, bool on) {
	if (!btn) return;
	lv_obj_set_style_bg_color(btn, on ? theme()->accent : theme()->surface_pressed, 0);
	lv_obj_t *lbl = lv_obj_get_child(btn, 0);
	if (lbl) {
		lv_obj_set_style_text_color(lbl, on ? theme_on_accent() : theme()->text_primary, 0);
	}
}

static void refresh_all(void) {
	int orient = (int)config_get_int("gba", "orient", 0);
	if (orient < 0 || orient > 2) orient = 0;
	bool portrait = (orient == 0);

	for (int i = 0; i < 3; i++) style_pill(orient_pills[i], i == orient);

	if (portrait) {
		int sz = (int)config_get_int("gba", "screen_size_p", 1);
		for (int i = 0; i < 5; i++) {
			lv_obj_set_hidden(size_pills[i], false);
			lv_label_set_text(lv_obj_get_child(size_pills[i], 0), P_SIZE_LABELS[i]);
			style_pill(size_pills[i], i == sz);
		}
	} else {
		int sz = (int)config_get_int("gba", "screen_size_l", 2);
		for (int i = 0; i < 5; i++) {
			lv_obj_set_hidden(size_pills[i], i >= 3);
			if (i < 3) {
				lv_label_set_text(lv_obj_get_child(size_pills[i], 0), L_SIZE_LABELS[i]);
				style_pill(size_pills[i], i == sz);
			}
		}
	}
	if (yoff_card) lv_obj_set_hidden(yoff_card, !portrait);
	int yoff = (int)config_get_int("gba", "screen_y_off", 0);
	for (int i = 0; i < 3; i++) style_pill(yoff_pills[i], YOFF_VALS[i] == yoff);

	int bs = (int)config_get_int("gba", "btn_scale", 100);
	for (int i = 0; i < 4; i++) style_pill(bscale_pills[i], BSCALE_VALS[i] == bs);

	int bo = (int)config_get_int("gba", "btn_opacity", 1);
	for (int i = 0; i < 5; i++) style_pill(bopa_pills[i], i == bo);

	int fs = (int)config_get_int("gba", "frameskip", 0);
	for (int i = 0; i < 3; i++) style_pill(fskip_pills[i], i == fs);

	int bm = (int)config_get_int("gba", "bios_mode", 0);
	for (int i = 0; i < 2; i++) style_pill(bios_pills[i], i == bm);

	int vmask = (int)config_get_int("gba", "ctrl_vis_mask", 0x3F);
	for (int i = 0; i < 6; i++) style_pill(vbtn_pills[i], (vmask & (1 << i)) != 0);

	for (int i = 0; i < GBA_HW_SLOT_COUNT; i++) {
		if (hw_val_labels[i]) {
			lv_label_set_text(hw_val_labels[i], hw_action_name(gba_hw_get((gba_hw_slot_t)i)));
		}
	}
}

static void orient_cb(lv_event_t *e) {
	config_set_int("gba", "orient", (int)(intptr_t)lv_event_get_user_data(e));
	config_save();
	refresh_all();
}

static void size_cb(lv_event_t *e) {
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	int orient = (int)config_get_int("gba", "orient", 0);
	config_set_int("gba", orient == 0 ? "screen_size_p" : "screen_size_l", idx);
	config_save();
	refresh_all();
}

static void yoff_cb(lv_event_t *e) {
	config_set_int("gba", "screen_y_off", YOFF_VALS[(int)(intptr_t)lv_event_get_user_data(e)]);
	config_save();
	refresh_all();
}

static void bscale_cb(lv_event_t *e) {
	config_set_int("gba", "btn_scale", BSCALE_VALS[(int)(intptr_t)lv_event_get_user_data(e)]);
	config_save();
	refresh_all();
}

static void bopa_cb(lv_event_t *e) {
	config_set_int("gba", "btn_opacity", (int)(intptr_t)lv_event_get_user_data(e));
	config_save();
	refresh_all();
}

static void fskip_cb(lv_event_t *e) {
	config_set_int("gba", "frameskip", (int)(intptr_t)lv_event_get_user_data(e));
	config_save();
	gba_refresh_settings();
	refresh_all();
}

static void bios_cb(lv_event_t *e) {
	config_set_int("gba", "bios_mode", (int)(intptr_t)lv_event_get_user_data(e));
	config_save();
	refresh_all();
}

static void preset_cb(lv_event_t *e) {
	int id = (int)(intptr_t)lv_event_get_user_data(e);
	gba_hw_apply_preset(id);
	refresh_all();
	toast_plain(tr("gba_preset_applied"));
}

static void hw_slot_cb(lv_event_t *e) {
	gba_hw_slot_t slot = (gba_hw_slot_t)(intptr_t)lv_event_get_user_data(e);
	gba_hw_action_t next = (gba_hw_action_t)(((int)gba_hw_get(slot) + 1) % GBA_HW_COUNT);
	gba_hw_set(slot, next);
	refresh_all();
}

static void mute_toggle_cb(lv_event_t *e) {
	(void)e;
	bool m = lv_obj_has_state(mute_switch, LV_STATE_CHECKED);
	config_set_int("gba", "mute", m ? 1 : 0);
	config_save();
	gba_set_muted(m);
}

static void hide_mapped_toggle_cb(lv_event_t *e) {
	(void)e;
	config_set_int("gba", "hide_mapped", lv_obj_has_state(hide_mapped_switch, LV_STATE_CHECKED) ? 1 : 0);
	config_save();
}

static void vbtn_toggle_cb(lv_event_t *e) {
	int bit = (int)(intptr_t)lv_event_get_user_data(e);
	int mask = (int)config_get_int("gba", "ctrl_vis_mask", 0x3F);
	mask ^= (1 << bit);
	config_set_int("gba", "ctrl_vis_mask", mask);
	config_save();
	refresh_all();
}

static void cc_toggle_cb(lv_event_t *e) {
	(void)e;
	config_set_int("gba", "color_correction", lv_obj_has_state(cc_switch, LV_STATE_CHECKED) ? 1 : 0);
	config_save();
	gba_refresh_settings();
}

static void lcd_grid_toggle_cb(lv_event_t *e) {
	(void)e;
	config_set_int("gba", "lcd_grid", lv_obj_has_state(lcd_grid_switch, LV_STATE_CHECKED) ? 1 : 0);
	config_save();
	gba_refresh_settings();
}

static void edit_layout_cb(lv_event_t *e) {
	(void)e;
	gbaplay_open_layout_editor();
}

static lv_obj_t *make_pill(lv_obj_t *parent, const char *text, bool translate, lv_event_cb_t cb, int value) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_size(btn, LV_SIZE_CONTENT, 38);
	lv_obj_set_style_pad_hor(btn, 12, 0);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, (void *)(intptr_t)value);

	lv_obj_t *lbl = lv_label_create(btn);
	lv_label_set_text(lbl, translate ? tr(text) : text);
	lv_obj_set_style_text_font(lbl, &font_ui_16, 0);
	lv_obj_center(lbl);
	return btn;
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

	lv_obj_t *title = lv_label_create(card);
	lv_label_set_text(title, tr(title_key));
	lv_obj_add_style(title, &theme_style_text, 0);
	lv_obj_set_style_text_font(title, &font_ui_18, 0);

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

static void add_hw_row(lv_obj_t *parent, int slot) {
	lv_obj_t *row = lv_btn_create(parent);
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
	lv_obj_add_event_cb(row, hw_slot_cb, LV_EVENT_CLICKED, (void *)(intptr_t)slot);

	lv_obj_t *k = lv_label_create(row);
	lv_label_set_text(k, HW_SLOT_NAMES[slot]);
	lv_obj_add_style(k, &theme_style_text, 0);
	lv_obj_set_style_text_font(k, &font_ui_16, 0);

	lv_obj_t *v = lv_label_create(row);
	lv_label_set_text(v, hw_action_name(gba_hw_get((gba_hw_slot_t)slot)));
	lv_obj_set_style_text_color(v, theme()->accent, 0);
	lv_obj_set_style_text_font(v, &font_ui_16, 0);
	hw_val_labels[slot] = v;
}

void gbasettings_init(gui_config_t *cfg) {
	gbasettings_screen = lv_obj_create(NULL);
	lv_obj_t *container = settingsrow_page(gbasettings_screen, cfg, "gba_settings");

	settingsrow_toggle(container, "gba_mute", &mute_switch, mute_toggle_cb);
	if (config_get_int("gba", "mute", 0) != 0) lv_obj_add_state(mute_switch, LV_STATE_CHECKED);

	lv_obj_t *orow = make_card(container, "gba_orientation", NULL);
	for (int i = 0; i < 3; i++) orient_pills[i] = make_pill(orow, ORIENT_LABELS[i], true, orient_cb, i);

	lv_obj_t *srow = make_card(container, "gba_screen_size", &size_card);
	for (int i = 0; i < 5; i++) size_pills[i] = make_pill(srow, P_SIZE_LABELS[i], false, size_cb, i);

	lv_obj_t *yrow = make_card(container, "gba_screen_pos", &yoff_card);
	for (int i = 0; i < 3; i++) yoff_pills[i] = make_pill(yrow, YOFF_LABELS[i], true, yoff_cb, i);

	lv_obj_t *bsrow = make_card(container, "gba_btn_size", NULL);
	for (int i = 0; i < 4; i++) bscale_pills[i] = make_pill(bsrow, BSCALE_LABELS[i], false, bscale_cb, i);

	lv_obj_t *borow = make_card(container, "gba_btn_opacity", NULL);
	for (int i = 0; i < 5; i++) bopa_pills[i] = make_pill(borow, BOPA_LABELS[i], i == 4, bopa_cb, i);

	settingsrow_toggle(container, "gba_hide_mapped", &hide_mapped_switch, hide_mapped_toggle_cb);
	if (config_get_int("gba", "hide_mapped", 1) != 0) lv_obj_add_state(hide_mapped_switch, LV_STATE_CHECKED);

	lv_obj_t *vrow = make_card(container, "gba_virtual_buttons", NULL);
	for (int i = 0; i < 6; i++) vbtn_pills[i] = make_pill(vrow, VBTN_LABELS[i], false, vbtn_toggle_cb, i);

	settingsrow_add(container, "gba_edit_buttons", NULL, edit_layout_cb, NULL);

	lv_obj_t *hw_card = NULL;
	lv_obj_t *prow = make_card(container, "gba_hw_mapping", &hw_card);
	for (int i = 0; i < 3; i++) make_pill(prow, PRESET_LABELS[i], true, preset_cb, i);
	for (int i = 0; i < GBA_HW_SLOT_COUNT; i++) add_hw_row(hw_card, i);

	lv_obj_t *fsrow = make_card(container, "gba_frameskip", NULL);
	for (int i = 0; i < 3; i++) fskip_pills[i] = make_pill(fsrow, FSKIP_LABELS[i], i == 0, fskip_cb, i);

	settingsrow_toggle(container, "gba_color_correction", &cc_switch, cc_toggle_cb);
	if (config_get_int("gba", "color_correction", 0) != 0) lv_obj_add_state(cc_switch, LV_STATE_CHECKED);

	settingsrow_toggle(container, "gba_lcd_grid", &lcd_grid_switch, lcd_grid_toggle_cb);
	if (config_get_int("gba", "lcd_grid", 0) != 0) lv_obj_add_state(lcd_grid_switch, LV_STATE_CHECKED);

	lv_obj_t *brow = make_card(container, "gba_bios", NULL);
	for (int i = 0; i < 2; i++) bios_pills[i] = make_pill(brow, BIOS_LABELS[i], true, bios_cb, i);

	lv_obj_t *note = lv_label_create(container);
	lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(note, lv_pct(100));
	lv_obj_add_style(note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(note, &font_ui_16, 0);
	lv_label_set_text(note, tr("gba_bios_note"));

	refresh_all();
	theme_register_refresh(refresh_all);
	switcher_attach_back_gesture(gbasettings_screen);
}
