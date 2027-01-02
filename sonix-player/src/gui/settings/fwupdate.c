#include "fwupdate.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "lvgl/lvgl.h"

#include "src/gui/board_profile.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/settings/ota_auto.h"
#include "src/gui/shell/gui.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/system/audio/usbhostmode.h"
#include "src/system/core/lang.h"
#include "src/system/device/firmware.h"
#include "src/system/device/ota.h"
#include "src/system/device/power.h"

#define MAX_SD_UPTS 8

typedef void (*action_fn)(void);

lv_obj_t *fwupdate_screen;

static lv_obj_t *chooser_box;
static lv_obj_t *ver_label;
static lv_obj_t *chooser_ota_btn;
static lv_obj_t *chooser_ota_lbl;
static lv_obj_t *chooser_sd_btn;
static lv_obj_t *chooser_sd_lbl;

static lv_obj_t *content_box;
static lv_obj_t *status_title;
static lv_obj_t *scroll_card;
static lv_obj_t *body_scroll;
static lv_obj_t *body_label;
static lv_obj_t *prog_bar;
static lv_obj_t *list_box;
static lv_obj_t *primary_btn;
static lv_obj_t *primary_lbl;
static lv_obj_t *back_btn;
static lv_obj_t *back_lbl;

static action_fn primary_action;
static action_fn back_action;

static lv_timer_t *ota_timer;
static bool holding_screen;
static bool ota_is_downloading;
static bool pending_auto_download;
static bool pending_show_release;
static bool showing_content;

static char sd_upts[MAX_SD_UPTS][512];
static int sd_upt_count;
static char selected_upt[512];
static char rel_msg[OTA_NOTES_MAX + 256];

static const char *t_or(const char *key, const char *fallback) {
	const char *v = tr(key);
	return (v && strcmp(v, key) != 0) ? v : fallback;
}

static void style_action_btn(lv_obj_t *btn, lv_obj_t *lbl, bool accent) {
	if (!btn || !lbl) {
		return;
	}
	lv_obj_remove_style(btn, &theme_style_switch, 0);
	lv_obj_remove_local_style_prop(btn, LV_STYLE_BG_COLOR, 0);
	lv_obj_remove_local_style_prop(btn, LV_STYLE_BG_OPA, 0);
	if (accent) {
		lv_obj_set_style_bg_color(btn, theme()->accent, 0);
		lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
	} else {
		lv_obj_add_style(btn, &theme_style_switch, 0);
	}
	lv_obj_set_style_text_color(lbl, accent ? theme_on_accent() : theme()->text_primary, 0);
	theme_glass_action_button(btn, accent);
}

static void set_primary_button(const char *text, action_fn action) {
	primary_action = action;
	if (!primary_btn || !primary_lbl) {
		return;
	}
	if (!text || !action) {
		lv_obj_set_hidden(primary_btn, true);
		return;
	}
	lv_label_set_text(primary_lbl, text);
	style_action_btn(primary_btn, primary_lbl, true);
	lv_obj_set_hidden(primary_btn, false);
}

static void set_back_button(const char *text, action_fn action) {
	back_action = action;
	if (!back_btn || !back_lbl) {
		return;
	}
	lv_label_set_text(back_lbl, text ? text : t_or("back", "Back"));
	style_action_btn(back_btn, back_lbl, false);
	lv_obj_set_hidden(back_btn, false);
}

static void primary_cb(lv_event_t *e) {
	(void)e;
	if (primary_action) {
		primary_action();
	}
}

static void back_cb(lv_event_t *e) {
	(void)e;
	if (back_action) {
		back_action();
	}
}

static void show_content_mode(const char *title) {
	showing_content = true;
	if (chooser_box) {
		lv_obj_set_hidden(chooser_box, true);
	}
	if (content_box) {
		lv_obj_set_hidden(content_box, false);
	}
	if (status_title) {
		lv_label_set_text(status_title, title ? title : "");
	}
}

static void set_body_text(const char *text, bool left_align) {
	if (!body_label || !body_scroll) {
		return;
	}
	lv_label_set_text(body_label, text ? text : "");
	lv_obj_set_style_text_align(body_label, left_align ? LV_TEXT_ALIGN_LEFT : LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_hidden(body_label, false);
	lv_obj_set_hidden(list_box, true);
	lv_obj_scroll_to_y(body_scroll, 0, LV_ANIM_OFF);
}

static void sd_install_async(void *unused) {
	(void)unused;
	if (!selected_upt[0]) {
		gui_notify_popup("system_update_file_missing");
		return;
	}
	if (!firmware_stage_sd_upt(selected_upt)) {
		gui_notify_popup("system_update_file_missing");
		return;
	}
	if (!usbhostmode_release(true)) {
		gui_notify_popup_long("usbhost_restore_failed");
		return;
	}
	ota_auto_release_taken();
	firmware_update_start();
}

static void ota_install_async(void *unused) {
	(void)unused;
	char path[512];
	if (!firmware_update_file_find(path, sizeof(path))) {
		gui_notify_popup("system_update_file_missing");
		return;
	}
	if (!usbhostmode_release(true)) {
		gui_notify_popup_long("usbhost_restore_failed");
		return;
	}
	ota_auto_release_taken();
	firmware_update_start();
}

static void show_chooser(void);
static void show_sd_picker(void);
static void ota_cancel_and_back(void);

static void confirm_sd_install(void) {
	show_chooser();
	lv_async_call(sd_install_async, NULL);
}

static void sd_item_cb(lv_event_t *e) {
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx < 0 || idx >= sd_upt_count) {
		return;
	}
	snprintf(selected_upt, sizeof(selected_upt), "%s", sd_upts[idx]);
	const char *base = strrchr(selected_upt, '/');
	base = base ? base + 1 : selected_upt;

	show_content_mode(base);
	lv_obj_set_hidden(prog_bar, true);
	char msg[320];
	snprintf(msg, sizeof(msg), "%s\n\n%s", base,
			 t_or("system_update_sd_confirm", "Install this firmware? The device will reboot into Recovery."));
	set_body_text(msg, false);

	set_primary_button(t_or("system_update_install_now", "Install Now"), confirm_sd_install);
	set_back_button(t_or("back", "Back"), show_sd_picker);
}

static void show_sd_picker(void) {
	if (ota_timer) {
		lv_timer_pause(ota_timer);
	}
	lv_obj_clean(list_box);
	lv_obj_set_hidden(prog_bar, true);
	show_content_mode(t_or("system_update_pick_sd", "Choose .upt from microSD"));

	sd_upt_count = firmware_list_sd_upts(sd_upts, MAX_SD_UPTS);
	if (sd_upt_count <= 0) {
		set_body_text(tr("system_update_file_missing"), false);
		set_primary_button(NULL, NULL);
		set_back_button(t_or("back", "Back"), show_chooser);
		return;
	}

	lv_obj_set_hidden(body_label, true);
	lv_obj_set_hidden(list_box, false);
	lv_obj_scroll_to_y(body_scroll, 0, LV_ANIM_OFF);
	for (int i = 0; i < sd_upt_count; i++) {
		const char *base = strrchr(sd_upts[i], '/');
		base = base ? base + 1 : sd_upts[i];
		struct stat st;
		double mb = (stat(sd_upts[i], &st) == 0) ? (double)st.st_size / (1024.0 * 1024.0) : 0.0;
		char line[160];
		snprintf(line, sizeof(line), "%s (%.1f MB)", base, mb);

		lv_obj_t *btn = lv_btn_create(list_box);
		lv_obj_set_width(btn, lv_pct(100));
		lv_obj_set_height(btn, LV_SIZE_CONTENT);
		lv_obj_set_style_min_height(btn, bp_pick(42, 54), 0);
		lv_obj_set_style_pad_ver(btn, 10, 0);
		lv_obj_set_style_pad_hor(btn, 12, 0);
		lv_obj_set_style_radius(btn, 10, 0);
		lv_obj_set_style_shadow_width(btn, 0, 0);
		lv_obj_add_style(btn, &theme_style_switch, 0);
		lv_obj_add_event_cb(btn, sd_item_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *lbl = lv_label_create(btn);
		lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
		lv_obj_set_width(lbl, lv_pct(100));
		lv_label_set_text(lbl, line);
		lv_obj_set_style_text_font(lbl, &font_ui_16, 0);
		lv_obj_set_style_text_color(lbl, theme()->text_primary, 0);
	}

	set_primary_button(NULL, NULL);
	set_back_button(t_or("back", "Back"), show_chooser);
}

static void ota_cancel_and_back(void) {
	ota_cancel();
	ota_acknowledge();
	show_chooser();
}

static void ota_dl_clicked(void) {
	if (!ota_download_start()) {
		show_content_mode(t_or("system_update_ota", "OTA Update (V3 Blade Nii)"));
		lv_obj_set_hidden(prog_bar, true);
		set_body_text(t_or("system_update_ota_failed", "Could not check or download update."), false);
		set_primary_button(NULL, NULL);
		set_back_button(t_or("back", "Back"), show_chooser);
		return;
	}
	ota_is_downloading = true;
	show_content_mode(t_or("system_update_ota", "OTA Update (V3 Blade Nii)"));
	lv_bar_set_value(prog_bar, 0, LV_ANIM_OFF);
	lv_obj_set_hidden(prog_bar, false);
	set_body_text(t_or("system_update_ota_downloading", "Downloading firmware..."), false);
	set_primary_button(NULL, NULL);
	set_back_button(tr("cancel"), ota_cancel_and_back);
	if (ota_timer) {
		lv_timer_resume(ota_timer);
	}
}

static void show_current_release(void) {
	const ota_release_t *rel = ota_release();
	if (!rel || !rel->tag[0]) {
		show_chooser();
		return;
	}
	char hdr[200];
	snprintf(hdr, sizeof(hdr), "%s (%s) · %.1f MB",
			 rel->name[0] ? rel->name : rel->tag, rel->tag,
			 (double)rel->size / (1024.0 * 1024.0));
	show_content_mode(hdr);
	snprintf(rel_msg, sizeof(rel_msg), "%s",
			 rel->notes[0] ? rel->notes : rel->tag);
	set_body_text(rel_msg, true);
	set_primary_button(t_or("system_update_ota_download", "Download & Install"), ota_dl_clicked);
	set_back_button(t_or("back", "Back"), ota_cancel_and_back);
}

static void ota_poll_cb(lv_timer_t *timer) {
	(void)timer;
	ota_state_t st = ota_state();
	if (st == OTA_CHECKING) {
		return;
	}
	if (st == OTA_DOWNLOADING) {
		long done = 0, total = 0;
		ota_progress(&done, &total);
		int pct = (total > 0) ? (int)((done * 100LL) / total) : 0;
		if (pct > 100) pct = 100;
		lv_bar_set_value(prog_bar, pct, LV_ANIM_OFF);
		char msg[160];
		snprintf(msg, sizeof(msg), "%s\n%.1f / %.1f MB (%d%%)",
				 t_or("system_update_ota_downloading", "Downloading firmware..."),
				 (double)done / (1024.0 * 1024.0),
				 (double)total / (1024.0 * 1024.0), pct);
		lv_label_set_text(body_label, msg);
		return;
	}
	if (st != OTA_FINISHED) {
		return;
	}

	if (ota_timer) {
		lv_timer_pause(ota_timer);
	}
	lv_obj_set_hidden(prog_bar, true);
	ota_result_t r = ota_result();
	if (ota_is_downloading && r == OTA_OK) {
		ota_acknowledge();
		show_chooser();
		lv_async_call(ota_install_async, NULL);
		return;
	}
	if (!ota_is_downloading && r == OTA_OK) {
		show_current_release();
		return;
	}

	const char *err_txt;
	switch (r) {
	case OTA_UP_TO_DATE:
		err_txt = t_or("system_update_ota_uptodate", "You are already on the latest version.");
		break;
	case OTA_NO_NETWORK:
		err_txt = t_or("system_update_ota_no_wifi", "Connect to Wi-Fi to check OTA updates.");
		break;
	default:
		err_txt = t_or("system_update_ota_failed", "Could not check or download update.");
		break;
	}
	ota_acknowledge();
	show_content_mode(t_or("system_update_ota", "OTA Update (V3 Blade Nii)"));
	set_body_text(err_txt, false);
	set_primary_button(NULL, NULL);
	set_back_button(t_or("back", "Back"), show_chooser);
}

static void ota_clicked(void) {
	ota_is_downloading = false;
	lv_obj_set_hidden(prog_bar, true);
	show_content_mode(t_or("system_update_ota", "OTA Update (V3 Blade Nii)"));
	set_body_text(t_or("system_update_ota_checking", "Checking GitHub releases..."), false);
	set_primary_button(NULL, NULL);
	set_back_button(tr("cancel"), ota_cancel_and_back);
	if (!ota_check_start()) {
		set_body_text(t_or("system_update_ota_failed", "Could not check or download update."), false);
		set_back_button(t_or("back", "Back"), show_chooser);
		return;
	}
	if (ota_timer) {
		lv_timer_resume(ota_timer);
	}
}

static void chooser_ota_cb(lv_event_t *e) {
	(void)e;
	ota_clicked();
}

static void chooser_sd_cb(lv_event_t *e) {
	(void)e;
	show_sd_picker();
}

static void show_chooser(void) {
	if (ota_timer) {
		lv_timer_pause(ota_timer);
	}
	showing_content = false;
	ota_is_downloading = false;
	if (prog_bar) {
		lv_obj_set_hidden(prog_bar, true);
	}
	if (content_box) {
		lv_obj_set_hidden(content_box, true);
	}
	if (chooser_box) {
		lv_obj_set_hidden(chooser_box, false);
	}
	if (ver_label) {
		const char *ver = ota_installed_version();
		lv_label_set_text(ver_label, (ver && ver[0]) ? ver : "V3 Blade Nii 2.6.2");
	}
	if (chooser_ota_lbl) {
		lv_label_set_text(chooser_ota_lbl, t_or("system_update_ota", "OTA Update (V3 Blade Nii)"));
	}
	if (chooser_sd_lbl) {
		lv_label_set_text(chooser_sd_lbl, t_or("system_update_pick_sd", "Choose .upt from microSD"));
	}
	style_action_btn(chooser_ota_btn, chooser_ota_lbl, true);
	style_action_btn(chooser_sd_btn, chooser_sd_lbl, false);
}

static void refresh_theme(void) {
	if (!fwupdate_screen) {
		return;
	}
	style_action_btn(chooser_ota_btn, chooser_ota_lbl, true);
	style_action_btn(chooser_sd_btn, chooser_sd_lbl, false);
	if (primary_btn && primary_lbl && !lv_obj_is_hidden(primary_btn)) {
		style_action_btn(primary_btn, primary_lbl, true);
	}
	if (back_btn && back_lbl) {
		style_action_btn(back_btn, back_lbl, false);
	}
	if (prog_bar) {
		lv_obj_set_style_bg_color(prog_bar, theme()->surface_pressed, LV_PART_MAIN);
		lv_obj_set_style_bg_color(prog_bar, theme()->accent, LV_PART_INDICATOR);
	}
	if (status_title) {
		lv_obj_set_style_text_color(status_title, theme()->accent, 0);
	}
	if (ver_label) {
		lv_obj_set_style_text_color(ver_label, theme()->text_secondary, 0);
	}
	if (body_label) {
		lv_obj_set_style_text_color(body_label, theme()->text_primary, 0);
	}
}

static bool fwupdate_back_guard(void) {
	if (ota_busy()) {
		ota_cancel_and_back();
		return true;
	}
	if (showing_content) {
		show_chooser();
		return true;
	}
	return false;
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	if (!holding_screen) {
		holding_screen = true;
		power_hold_screen_on(true);
	}
	if (pending_auto_download) {
		pending_auto_download = false;
		pending_show_release = false;
		ota_dl_clicked();
		return;
	}
	if (pending_show_release) {
		pending_show_release = false;
		const ota_release_t *rel = ota_release();
		if (rel && rel->tag[0]) {
			show_current_release();
		} else {
			ota_clicked();
		}
		return;
	}
	show_chooser();
}

static void screen_unloaded_cb(lv_event_t *e) {
	(void)e;
	if (ota_busy()) {
		ota_cancel();
	}
	if (ota_timer) {
		lv_timer_pause(ota_timer);
	}
	if (holding_screen) {
		holding_screen = false;
		power_hold_screen_on(false);
	}
}

void fwupdate_init(gui_config_t *cfg) {
	int top = settingsrow_content_top(cfg);
	int pad = cfg->padding;
	int btn_h = bp_pick(48, 56);

	lv_obj_add_style(fwupdate_screen, &theme_style_screen, 0);
	settingsrow_title(fwupdate_screen, cfg, "system_update_firmware");

	lv_obj_t *root = lv_obj_create(fwupdate_screen);
	lv_obj_remove_style_all(root);
	lv_obj_set_size(root, cfg->screen_width, cfg->screen_height - top);
	lv_obj_set_pos(root, 0, top);
	lv_obj_set_style_pad_hor(root, pad, 0);
	lv_obj_set_style_pad_top(root, bp_pick(4, 8), 0);
	lv_obj_set_style_pad_bottom(root, pad, 0);
	lv_obj_set_scrollable(root, false);
	lv_obj_set_flex_flow(root, LV_FLEX_FLOW_COLUMN);

	/* ---- State 1: Two centered buttons ---- */
	chooser_box = lv_obj_create(root);
	lv_obj_remove_style_all(chooser_box);
	lv_obj_set_width(chooser_box, lv_pct(100));
	lv_obj_set_flex_grow(chooser_box, 1);
	lv_obj_set_style_pad_row(chooser_box, bp_pick(14, 18), 0);
	lv_obj_set_scrollable(chooser_box, false);
	lv_obj_set_flex_flow(chooser_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(chooser_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	ver_label = lv_label_create(chooser_box);
	lv_obj_set_width(ver_label, lv_pct(100));
	lv_label_set_long_mode(ver_label, LV_LABEL_LONG_WRAP);
	lv_obj_add_style(ver_label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(ver_label, &font_ui_18, 0);
	lv_obj_set_style_text_align(ver_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_margin_bottom(ver_label, bp_pick(6, 10), 0);

	chooser_ota_btn = lv_btn_create(chooser_box);
	lv_obj_set_width(chooser_ota_btn, lv_pct(100));
	lv_obj_set_height(chooser_ota_btn, btn_h);
	lv_obj_set_style_radius(chooser_ota_btn, bp_pick(12, 14), 0);
	lv_obj_set_style_shadow_width(chooser_ota_btn, 0, 0);
	lv_obj_add_event_cb(chooser_ota_btn, chooser_ota_cb, LV_EVENT_CLICKED, NULL);
	chooser_ota_lbl = lv_label_create(chooser_ota_btn);
	lv_obj_set_style_text_font(chooser_ota_lbl, &font_ui_18, 0);
	lv_obj_center(chooser_ota_lbl);

	chooser_sd_btn = lv_btn_create(chooser_box);
	lv_obj_set_width(chooser_sd_btn, lv_pct(100));
	lv_obj_set_height(chooser_sd_btn, btn_h);
	lv_obj_set_style_radius(chooser_sd_btn, bp_pick(12, 14), 0);
	lv_obj_set_style_shadow_width(chooser_sd_btn, 0, 0);
	lv_obj_add_event_cb(chooser_sd_btn, chooser_sd_cb, LV_EVENT_CLICKED, NULL);
	chooser_sd_lbl = lv_label_create(chooser_sd_btn);
	lv_obj_set_style_text_font(chooser_sd_lbl, &font_ui_18, 0);
	lv_obj_center(chooser_sd_lbl);

	/* ---- State 2: Full-height scrollable overlay + pinned footer ---- */
	content_box = lv_obj_create(root);
	lv_obj_remove_style_all(content_box);
	lv_obj_set_width(content_box, lv_pct(100));
	lv_obj_set_flex_grow(content_box, 1);
	lv_obj_set_style_pad_row(content_box, bp_pick(8, 12), 0);
	lv_obj_set_scrollable(content_box, false);
	lv_obj_set_flex_flow(content_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_hidden(content_box, true);

	status_title = lv_label_create(content_box);
	lv_obj_set_width(status_title, lv_pct(100));
	lv_label_set_long_mode(status_title, LV_LABEL_LONG_WRAP);
	lv_obj_set_style_text_font(status_title, &font_ui_18, 0);
	lv_obj_set_style_text_color(status_title, theme()->accent, 0);
	lv_obj_set_style_text_align(status_title, LV_TEXT_ALIGN_LEFT, 0);

	scroll_card = lv_obj_create(content_box);
	lv_obj_set_width(scroll_card, lv_pct(100));
	lv_obj_set_flex_grow(scroll_card, 1);
	lv_obj_add_style(scroll_card, &theme_style_card, 0);
	lv_obj_set_style_radius(scroll_card, bp_pick(12, 14), 0);
	lv_obj_set_style_border_width(scroll_card, 0, 0);
	lv_obj_set_style_shadow_width(scroll_card, 0, 0);
	lv_obj_set_style_pad_all(scroll_card, bp_pick(10, 14), 0);
	lv_obj_set_scrollable(scroll_card, false);
	lv_obj_set_flex_flow(scroll_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(scroll_card, 8, 0);

	prog_bar = lv_bar_create(scroll_card);
	lv_obj_set_width(prog_bar, lv_pct(100));
	lv_obj_set_height(prog_bar, 12);
	lv_bar_set_range(prog_bar, 0, 100);
	lv_obj_set_style_radius(prog_bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
	lv_obj_set_style_radius(prog_bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
	lv_obj_set_style_bg_color(prog_bar, theme()->surface_pressed, LV_PART_MAIN);
	lv_obj_set_style_bg_color(prog_bar, theme()->accent, LV_PART_INDICATOR);
	lv_obj_set_hidden(prog_bar, true);

	body_scroll = lv_obj_create(scroll_card);
	lv_obj_remove_style_all(body_scroll);
	lv_obj_set_width(body_scroll, lv_pct(100));
	lv_obj_set_flex_grow(body_scroll, 1);
	lv_obj_set_style_pad_right(body_scroll, 6, 0);
	lv_obj_set_scrollable(body_scroll, true);
	lv_obj_set_scroll_dir(body_scroll, LV_DIR_VER);
	lv_obj_set_scrollbar_mode(body_scroll, LV_SCROLLBAR_MODE_AUTO);
	lv_obj_set_flex_flow(body_scroll, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(body_scroll, 6, 0);

	body_label = lv_label_create(body_scroll);
	lv_label_set_long_mode(body_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(body_label, lv_pct(100));
	lv_obj_add_style(body_label, &theme_style_text, 0);
	lv_obj_set_style_text_font(body_label, &font_ui_16, 0);
	lv_obj_set_style_text_align(body_label, LV_TEXT_ALIGN_LEFT, 0);

	list_box = lv_obj_create(body_scroll);
	lv_obj_remove_style_all(list_box);
	lv_obj_set_width(list_box, lv_pct(100));
	lv_obj_set_height(list_box, LV_SIZE_CONTENT);
	lv_obj_set_style_pad_row(list_box, 8, 0);
	lv_obj_set_scrollable(list_box, false);
	lv_obj_set_flex_flow(list_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_hidden(list_box, true);

	lv_obj_t *footer_bar = lv_obj_create(content_box);
	lv_obj_remove_style_all(footer_bar);
	lv_obj_set_width(footer_bar, lv_pct(100));
	lv_obj_set_height(footer_bar, LV_SIZE_CONTENT);
	lv_obj_set_style_pad_row(footer_bar, bp_pick(8, 10), 0);
	lv_obj_set_scrollable(footer_bar, false);
	lv_obj_set_flex_flow(footer_bar, LV_FLEX_FLOW_COLUMN);

	primary_btn = lv_btn_create(footer_bar);
	lv_obj_set_width(primary_btn, lv_pct(100));
	lv_obj_set_height(primary_btn, bp_pick(44, 52));
	lv_obj_set_style_radius(primary_btn, bp_pick(10, 12), 0);
	lv_obj_set_style_shadow_width(primary_btn, 0, 0);
	lv_obj_add_event_cb(primary_btn, primary_cb, LV_EVENT_CLICKED, NULL);
	primary_lbl = lv_label_create(primary_btn);
	lv_obj_set_style_text_font(primary_lbl, &font_ui_18, 0);
	lv_obj_center(primary_lbl);
	lv_obj_set_hidden(primary_btn, true);

	back_btn = lv_btn_create(footer_bar);
	lv_obj_set_width(back_btn, lv_pct(100));
	lv_obj_set_height(back_btn, bp_pick(42, 48));
	lv_obj_set_style_radius(back_btn, bp_pick(10, 12), 0);
	lv_obj_set_style_shadow_width(back_btn, 0, 0);
	lv_obj_add_event_cb(back_btn, back_cb, LV_EVENT_CLICKED, NULL);
	back_lbl = lv_label_create(back_btn);
	lv_obj_set_style_text_font(back_lbl, &font_ui_18, 0);
	lv_obj_center(back_lbl);

	ota_timer = lv_timer_create(ota_poll_cb, 200, NULL);
	lv_timer_pause(ota_timer);

	show_chooser();
	theme_register_refresh(refresh_theme);
	switcher_set_back_guard(fwupdate_screen, fwupdate_back_guard);
	switcher_attach_back_gesture(fwupdate_screen);
	switcher_attach_back_gesture(root);
	switcher_attach_back_gesture(body_scroll);
	lv_obj_add_event_cb(fwupdate_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(fwupdate_screen, screen_unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
}

void fwupdate_show(void) {
	if (!fwupdate_screen) {
		return;
	}
	pending_auto_download = false;
	switch_screen(fwupdate_screen);
}

void fwupdate_start_download(void) {
	if (!fwupdate_screen) {
		return;
	}
	pending_auto_download = true;
	pending_show_release = false;
	switch_screen(fwupdate_screen);
}

void fwupdate_show_release(void) {
	if (!fwupdate_screen) {
		return;
	}
	pending_auto_download = false;
	pending_show_release = true;
	switch_screen(fwupdate_screen);
}
