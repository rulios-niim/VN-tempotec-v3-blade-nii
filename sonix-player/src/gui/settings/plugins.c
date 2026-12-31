#include "plugins.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "lvgl/lvgl.h"

#include "src/gui/fonts/fonts.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/gui/tools/extpluginspage.h"
#include "src/system/addons/addons.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"

lv_obj_t *plugins_screen;

static int active_tab = 0; /* 0 = Built-in, 1 = External (SD) */
static lv_obj_t *tab_pills[2];
static lv_obj_t *rescan_btn;
static lv_obj_t *builtin_list;
static lv_obj_t *external_list;

static void addon_switch_cb(lv_event_t *e) {
	lv_obj_t *sw = lv_event_get_target(e);
	const char *id = lv_obj_get_user_data(sw);
	if (!id) return;
	bool on = lv_obj_has_state(sw, LV_STATE_CHECKED);
	if (!addons_set(id, on)) {
		if (on) lv_obj_remove_state(sw, LV_STATE_CHECKED);
		else lv_obj_add_state(sw, LV_STATE_CHECKED);
		toast_error(tr("addon_save_failed"));
		return;
	}
	toast_success(tr("addon_restart_needed"));
}

static void section_heading(lv_obj_t *list, const char *key) {
	lv_obj_t *label = lv_label_create(list);
	lv_label_set_text(label, tr(key));
	lv_obj_add_style(label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(label, &font_ui_14, 0);
	lv_obj_set_width(label, lv_pct(100));
	lv_obj_set_style_pad_top(label, 14, 0);
	lv_obj_set_style_pad_left(label, 6, 0);
	lv_obj_set_style_pad_bottom(label, 2, 0);
}

static void section_note(lv_obj_t *list, const char *key, int font_size) {
	lv_obj_t *label = lv_label_create(list);
	lv_label_set_text(label, tr(key));
	lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
	lv_obj_add_style(label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(label, font_size == 22 ? &font_ui_22 : &font_ui_14, 0);
	lv_obj_set_width(label, lv_pct(100));
	lv_obj_set_style_pad_left(label, 6, 0);
	lv_obj_set_style_pad_bottom(label, 6, 0);
}

static void apply_tab_ui(void) {
	for (int i = 0; i < 2; i++) {
		if (tab_pills[i]) {
			settingsrow_pill_active(tab_pills[i], active_tab == i);
		}
	}
	if (builtin_list) lv_obj_set_hidden(builtin_list, active_tab != 0);
	if (external_list) lv_obj_set_hidden(external_list, active_tab != 1);
	if (rescan_btn) lv_obj_set_hidden(rescan_btn, active_tab != 1);
	if (active_tab == 1 && external_list) {
		extpluginspage_populate_list(external_list);
	}
}

static void tab_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx != 0 && idx != 1) return;
	active_tab = idx;
	apply_tab_ui();
}

static void rescan_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	extpluginspage_rescan_and_refresh();
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	apply_tab_ui();
}

static void theme_refresh_cb(void) {
	apply_tab_ui();
}

void plugins_init(gui_config_t *cfg) {
	plugins_screen = lv_obj_create(NULL);
	lv_obj_add_style(plugins_screen, &theme_style_screen, 0);
	lv_obj_t *title = settingsrow_title(plugins_screen, cfg, "plugins");
	settingsrow_title_corner_slots(title, cfg, 2);

	rescan_btn = lv_btn_create(plugins_screen);
	lv_obj_set_size(rescan_btn, LV_SIZE_CONTENT, 30);
	lv_obj_set_style_radius(rescan_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_hor(rescan_btn, 10, 0);
	lv_obj_set_style_bg_color(rescan_btn, theme()->accent, 0);
	lv_obj_set_style_border_width(rescan_btn, 0, 0);
	lv_obj_set_style_shadow_width(rescan_btn, 0, 0);
	lv_obj_align(rescan_btn, LV_ALIGN_TOP_RIGHT, -(int)cfg->padding,
				 (int)cfg->top_bar_height + (int)cfg->padding + (settingsrow_corner_button_size(cfg) - 30) / 2);
	lv_obj_add_event_cb(rescan_btn, rescan_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *rl = lv_label_create(rescan_btn);
	lv_label_set_text(rl, tr("sd_plugins_rescan"));
	lv_obj_set_style_text_font(rl, &font_ui_14, 0);
	lv_obj_set_style_text_color(rl, theme_on_accent(), 0);
	lv_obj_center(rl);

	int top = settingsrow_content_top(cfg);
	int pad = (int)cfg->padding;
	int tab_h = 36;

	lv_obj_t *tab_bar = lv_obj_create(plugins_screen);
	lv_obj_remove_style_all(tab_bar);
	lv_obj_set_pos(tab_bar, pad, top);
	lv_obj_set_size(tab_bar, (int)cfg->screen_width - pad * 2, tab_h);
	lv_obj_set_flex_flow(tab_bar, LV_FLEX_FLOW_ROW);
	lv_obj_set_style_pad_column(tab_bar, 8, 0);
	lv_obj_set_scrollable(tab_bar, false);

	tab_pills[0] = settingsrow_pill(tab_bar, "plugins_tab_builtin", 0, tab_cb);
	tab_pills[1] = settingsrow_pill(tab_bar, "plugins_tab_external", 1, tab_cb);
	for (int i = 0; i < 2; i++) {
		lv_obj_set_flex_grow(tab_pills[i], 1);
		lv_obj_set_height(tab_pills[i], tab_h);
	}

	int list_top = top + tab_h + 8;
	int list_h = (int)cfg->screen_height - list_top;

	builtin_list = lv_obj_create(plugins_screen);
	lv_obj_remove_style_all(builtin_list);
	lv_obj_set_pos(builtin_list, 0, list_top);
	lv_obj_set_size(builtin_list, (int)cfg->screen_width, list_h);
	lv_obj_set_style_pad_hor(builtin_list, pad, 0);
	lv_obj_set_style_pad_bottom(builtin_list, 20, 0);
	lv_obj_set_style_pad_row(builtin_list, 8, 0);
	lv_obj_set_flex_flow(builtin_list, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_scroll_dir(builtin_list, LV_DIR_VER);
	lv_obj_set_scrollbar_mode(builtin_list, LV_SCROLLBAR_MODE_AUTO);
	switcher_mark_fresh_start(builtin_list);

	section_note(builtin_list, "plugins_note", 14);
	const char *section = NULL;
	for (int i = 0; i < addons_count(); i++) {
		const addon_t *addon = addons_at(i);
		if (!addon) continue;
		if (!section || strcmp(section, addon->section) != 0) {
			section = addon->section;
			section_heading(builtin_list, section);
		}
		lv_obj_t *sw = NULL;
		settingsrow_toggle(builtin_list, addon->label, &sw, addon_switch_cb);
		section_note(builtin_list, addon->note, 22);
		if (!sw) continue;
		lv_obj_set_user_data(sw, (void *)addon->id);
		if (addons_enabled(addon->id)) {
			lv_obj_add_state(sw, LV_STATE_CHECKED);
		}
	}

	external_list = lv_obj_create(plugins_screen);
	lv_obj_remove_style_all(external_list);
	lv_obj_set_pos(external_list, 0, list_top);
	lv_obj_set_size(external_list, (int)cfg->screen_width, list_h);
	lv_obj_set_style_pad_hor(external_list, pad, 0);
	lv_obj_set_style_pad_bottom(external_list, 20, 0);
	lv_obj_set_style_pad_row(external_list, 8, 0);
	lv_obj_set_flex_flow(external_list, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_scroll_dir(external_list, LV_DIR_VER);
	lv_obj_set_scrollbar_mode(external_list, LV_SCROLLBAR_MODE_AUTO);
	switcher_mark_fresh_start(external_list);

	player_sheet_attach_drag(builtin_list, true);
	player_sheet_attach_drag(external_list, true);
	lv_obj_add_event_cb(plugins_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	theme_register_refresh(theme_refresh_cb);
	switcher_attach_back_gesture(plugins_screen);
	apply_tab_ui();
}
