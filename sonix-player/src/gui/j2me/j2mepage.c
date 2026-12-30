#include "j2mepage.h"

#include <stdio.h>
#include <string.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/j2me/j2meplay.h"
#include "src/gui/j2me/j2mesettings.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/core/lang.h"
#include "src/system/j2me/j2me.h"

lv_obj_t *j2mepage_screen;

#define J2ME_MAX_ROMS 64

static gui_config_t *page_cfg;
static lv_obj_t *list_box;
static lv_obj_t *status_lbl;
static lv_obj_t *preview_modal;
static j2me_rom_t roms[J2ME_MAX_ROMS];
static int rom_count;

static void close_preview_cb(lv_event_t *e) {
	(void)e;
	if (preview_modal) {
		lv_obj_delete(preview_modal);
		preview_modal = NULL;
	}
}

static void open_settings_cb(lv_event_t *e) {
	(void)e;
	if (preview_modal) {
		lv_obj_delete(preview_modal);
		preview_modal = NULL;
	}
	if (j2mesettings_screen) switch_screen(j2mesettings_screen);
}

static void show_preview_sheet(const j2me_rom_t *rom) {
	if (preview_modal) {
		lv_obj_delete(preview_modal);
		preview_modal = NULL;
	}
	lv_obj_t *veil = lv_obj_create(lv_layer_top());
	lv_obj_remove_style_all(veil);
	lv_obj_set_size(veil, lv_pct(100), lv_pct(100));
	lv_obj_set_style_bg_color(veil, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(veil, LV_OPA_70, 0);
	lv_obj_set_clickable(veil, true);
	lv_obj_add_event_cb(veil, close_preview_cb, LV_EVENT_CLICKED, NULL);
	preview_modal = veil;

	lv_obj_t *box = lv_obj_create(veil);
	lv_obj_remove_style_all(box);
	lv_obj_set_size(box, 290, LV_SIZE_CONTENT);
	lv_obj_center(box);
	lv_obj_set_style_bg_color(box, theme()->surface, 0);
	lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(box, 16, 0);
	lv_obj_set_style_border_width(box, 1, 0);
	lv_obj_set_style_border_color(box, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(box, LV_OPA_30, 0);
	lv_obj_set_style_pad_all(box, 14, 0);
	lv_obj_set_style_pad_row(box, 8, 0);
	lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_clickable(box, true);

	lv_obj_t *title = lv_label_create(box);
	lv_label_set_text(title, rom->name);
	lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
	lv_obj_set_width(title, lv_pct(100));
	lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(title, &font_ui_18, 0);
	lv_obj_set_style_text_color(title, theme()->text_primary, 0);

	// Mini virtual keypad preview reflecting active vpad_mask & opacity.
	int mask = j2me_vpad_mask();
	static const lv_opa_t OPAS[4] = {255, 178, 115, 64};
	lv_opa_t opa = OPAS[j2me_vpad_opacity_idx()];

	lv_obj_t *pad_preview = lv_obj_create(box);
	lv_obj_remove_style_all(pad_preview);
	lv_obj_set_size(pad_preview, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_color(pad_preview, lv_color_make(12, 16, 22), 0);
	lv_obj_set_style_bg_opa(pad_preview, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(pad_preview, 10, 0);
	lv_obj_set_style_pad_all(pad_preview, 8, 0);
	lv_obj_set_style_pad_row(pad_preview, 6, 0);
	lv_obj_set_flex_flow(pad_preview, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(pad_preview, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	char cfg_line[160];
	snprintf(cfg_line, sizeof(cfg_line), "V-Pad: %s%s%s%s",
			 (mask & J2ME_VPAD_DPAD) ? "D-Pad " : "",
			 (mask & J2ME_VPAD_SOFT) ? "Soft " : "",
			 (mask & J2ME_VPAD_OK) ? "OK " : "",
			 (mask & J2ME_VPAD_NUMPAD) ? "0-9/*/#" : "");
	if (!mask) snprintf(cfg_line, sizeof(cfg_line), "V-Pad: Hidden (HW keys only)");
	lv_obj_t *vp = lv_label_create(pad_preview);
	lv_label_set_text(vp, cfg_line);
	lv_obj_set_style_text_font(vp, &font_ui_14, 0);
	lv_obj_set_style_text_color(vp, theme()->accent, 0);
	lv_obj_set_style_text_opa(vp, opa, 0);

	if (mask & J2ME_VPAD_SOFT) {
		lv_obj_t *sr = lv_label_create(pad_preview);
		lv_label_set_text(sr, "[ L-Soft ]    [ OK ]    [ R-Soft ]");
		lv_obj_set_style_text_font(sr, &font_ui_14, 0);
		lv_obj_set_style_text_color(sr, lv_color_white(), 0);
		lv_obj_set_style_text_opa(sr, opa, 0);
	} else if (mask & J2ME_VPAD_OK) {
		lv_obj_t *ok = lv_label_create(pad_preview);
		lv_label_set_text(ok, "[  OK / FIRE  ]");
		lv_obj_set_style_text_font(ok, &font_ui_14, 0);
		lv_obj_set_style_text_color(ok, lv_color_white(), 0);
		lv_obj_set_style_text_opa(ok, opa, 0);
	}
	if (mask & J2ME_VPAD_DPAD) {
		lv_obj_t *dp = lv_label_create(pad_preview);
		lv_label_set_text(dp, "    ^    \n<   o   >\n    v    ");
		lv_obj_set_style_text_align(dp, LV_TEXT_ALIGN_CENTER, 0);
		lv_obj_set_style_text_font(dp, &font_ui_14, 0);
		lv_obj_set_style_text_color(dp, lv_color_white(), 0);
		lv_obj_set_style_text_opa(dp, opa, 0);
	}
	if (mask & J2ME_VPAD_NUMPAD) {
		lv_obj_t *np = lv_label_create(pad_preview);
		lv_label_set_text(np, "1 2 3 | 4 5 6 | 7 8 9 | * 0 #");
		lv_obj_set_style_text_font(np, &font_ui_14, 0);
		lv_obj_set_style_text_color(np, lv_color_white(), 0);
		lv_obj_set_style_text_opa(np, opa, 0);
	}

	char hw_buf[192];
	snprintf(hw_buf, sizeof(hw_buf), "V+:%s  V-:%s\nPrev:%s  Play:%s  Next:%s",
			 j2me_hw_action_name(j2me_hw_get(J2ME_HW_VOL_UP)),
			 j2me_hw_action_name(j2me_hw_get(J2ME_HW_VOL_DN)),
			 j2me_hw_action_name(j2me_hw_get(J2ME_HW_PREV)),
			 j2me_hw_action_name(j2me_hw_get(J2ME_HW_PLAY)),
			 j2me_hw_action_name(j2me_hw_get(J2ME_HW_NEXT)));
	lv_obj_t *hwl = lv_label_create(box);
	lv_label_set_text(hwl, hw_buf);
	lv_obj_set_width(hwl, lv_pct(100));
	lv_obj_set_style_text_align(hwl, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(hwl, &font_ui_14, 0);
	lv_obj_set_style_text_color(hwl, theme()->text_secondary, 0);

	lv_obj_t *info = lv_label_create(box);
	lv_label_set_text(info, tr("j2me_runtime_missing"));
	lv_label_set_long_mode(info, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(info, lv_pct(100));
	lv_obj_set_style_text_align(info, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(info, &font_ui_14, 0);
	lv_obj_set_style_text_color(info, theme()->text_secondary, 0);

	lv_obj_t *btns = lv_obj_create(box);
	lv_obj_remove_style_all(btns);
	lv_obj_set_size(btns, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW);
	lv_obj_set_style_pad_column(btns, 8, 0);

	lv_obj_t *b_cfg = lv_btn_create(btns);
	lv_obj_remove_style_all(b_cfg);
	lv_obj_set_flex_grow(b_cfg, 1);
	lv_obj_set_height(b_cfg, 36);
	lv_obj_set_style_radius(b_cfg, 18, 0);
	lv_obj_set_style_bg_color(b_cfg, theme()->surface_pressed, 0);
	lv_obj_set_style_bg_opa(b_cfg, LV_OPA_COVER, 0);
	lv_obj_add_event_cb(b_cfg, open_settings_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *cl = lv_label_create(b_cfg);
	lv_label_set_text(cl, tr("settings"));
	lv_obj_set_style_text_font(cl, &font_ui_14, 0);
	lv_obj_set_style_text_color(cl, theme()->text_primary, 0);
	lv_obj_center(cl);

	lv_obj_t *b_ok = lv_btn_create(btns);
	lv_obj_remove_style_all(b_ok);
	lv_obj_set_flex_grow(b_ok, 1);
	lv_obj_set_height(b_ok, 36);
	lv_obj_set_style_radius(b_ok, 18, 0);
	lv_obj_set_style_bg_color(b_ok, theme()->accent, 0);
	lv_obj_set_style_bg_opa(b_ok, LV_OPA_COVER, 0);
	lv_obj_add_event_cb(b_ok, close_preview_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *ol = lv_label_create(b_ok);
	lv_label_set_text(ol, tr("ok"));
	lv_obj_set_style_text_font(ol, &font_ui_14, 0);
	lv_obj_set_style_text_color(ol, theme_on_accent(), 0);
	lv_obj_center(ol);
}

static void launch_rom_cb(lv_event_t *e) {
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx < 0 || idx >= rom_count) return;
	const char *sd = page_cfg ? page_cfg->sd_root_path : "";
#if J2ME_CORE
	j2meplay_open(sd, roms[idx].path, roms[idx].name);
#else
	int rc = j2me_launch(sd, roms[idx].path);
	if (rc < 0) {
		show_preview_sheet(&roms[idx]);
	} else if (rc > 0) {
		toast_error("j2me_launch_failed");
	}
#endif
}

static void rebuild_list(void) {
	if (!list_box) return;
	lv_obj_clean(list_box);
	const char *sd = page_cfg ? page_cfg->sd_root_path : "";
	rom_count = j2me_scan(sd, roms, J2ME_MAX_ROMS);

	if (status_lbl) {
		char bin[256];
		bool rt_ok = j2me_runtime_available(sd, bin, sizeof(bin));
		if (rom_count == 0) {
			lv_label_set_text(status_lbl, tr("j2me_empty_note"));
		} else {
			lv_label_set_text(status_lbl, rt_ok ? tr("j2me_runtime_ready") : tr("j2me_runtime_hint"));
		}
		lv_obj_set_hidden(status_lbl, false);
	}

	for (int i = 0; i < rom_count; i++) {
		lv_obj_t *row = lv_btn_create(list_box);
		lv_obj_set_width(row, lv_pct(100));
		lv_obj_set_height(row, 48);
		lv_obj_add_style(row, &theme_style_card, 0);
		lv_obj_add_style(row, &theme_style_card_pressed, LV_STATE_PRESSED);
		lv_obj_set_style_radius(row, 10, 0);
		lv_obj_set_style_border_width(row, 0, 0);
		lv_obj_set_style_shadow_width(row, 0, 0);
		lv_obj_set_style_pad_hor(row, 12, 0);
		lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
		lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
		lv_obj_add_event_cb(row, launch_rom_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *nl = lv_label_create(row);
		lv_label_set_text(nl, roms[i].name);
		lv_label_set_long_mode(nl, LV_LABEL_LONG_DOT);
		lv_obj_set_flex_grow(nl, 1);
		lv_obj_add_style(nl, &theme_style_text, 0);
		lv_obj_set_style_text_font(nl, &font_ui_16, 0);

		char sz[24];
		snprintf(sz, sizeof(sz), "%u KB", (unsigned)roms[i].size_kb);
		lv_obj_t *sl = lv_label_create(row);
		lv_label_set_text(sl, sz);
		lv_obj_add_style(sl, &theme_style_text_dim, 0);
		lv_obj_set_style_text_font(sl, &font_ui_14, 0);
	}
}

static void loaded_cb(lv_event_t *e) {
	(void)e;
	rebuild_list();
}

void j2mepage_init(gui_config_t *cfg) {
	page_cfg = cfg;
	j2mepage_screen = lv_obj_create(NULL);
	lv_obj_t *c = settingsrow_page(j2mepage_screen, cfg, "j2me");

	lv_obj_t *title = settingsrow_page_title(j2mepage_screen);
	settingsrow_title_corner_slots(title, cfg, 1);

	lv_obj_t *gear = lv_btn_create(j2mepage_screen);
	settingsrow_place_corner_button(gear, cfg, 0);
	lv_obj_set_style_bg_opa(gear, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(gear, 0, 0);
	lv_obj_set_style_shadow_width(gear, 0, 0);
	lv_obj_add_event_cb(gear, open_settings_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *gi = lv_image_create(gear);
	lv_image_set_src(gi, &icon_music_settings);
	lv_obj_add_style(gi, &theme_style_icon, 0);
	settingsrow_scale_corner_icon(gi, cfg);
	lv_obj_center(gi);

	status_lbl = lv_label_create(c);
	lv_label_set_long_mode(status_lbl, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(status_lbl, lv_pct(100));
	lv_obj_add_style(status_lbl, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(status_lbl, &font_ui_14, 0);

	list_box = lv_obj_create(c);
	lv_obj_remove_style_all(list_box);
	lv_obj_set_size(list_box, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(list_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(list_box, 8, 0);
	lv_obj_set_scrollable(list_box, false);

	lv_obj_add_event_cb(j2mepage_screen, loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_attach_back_gesture(j2mepage_screen);
}

void j2mepage_open(void) {
	if (j2mepage_screen) switch_screen(j2mepage_screen);
}
