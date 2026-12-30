#include "fwupdate.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "lvgl/lvgl.h"

#include "src/gui/board_profile.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/gui.h"
#include "src/gui/shell/theme.h"
#include "src/system/audio/usbhostmode.h"
#include "src/system/core/lang.h"
#include "src/system/device/firmware.h"
#include "src/system/device/ota.h"
#include "src/system/device/power.h"

#define CARD_W 420
#define BUTTON_H 56
#define COMPACT_BUTTON_H 42
#define BUTTONS 3
#define MAX_SD_UPTS 8

typedef void (*action_fn)(void);

static lv_obj_t *veil;
static lv_obj_t *card;
static lv_obj_t *title_label;
static lv_obj_t *body_label;
static lv_obj_t *prog_bar;
static lv_obj_t *list_box;
static lv_obj_t *buttons[BUTTONS];
static lv_obj_t *button_labels[BUTTONS];
static action_fn button_actions[BUTTONS];
static lv_timer_t *ota_timer;
static bool holding_screen;
static bool ota_is_downloading;

static char sd_upts[MAX_SD_UPTS][512];
static int sd_upt_count;
static char selected_upt[512];

static const char *t_or(const char *key, const char *fallback) {
	const char *v = tr(key);
	return (v && strcmp(v, key) != 0) ? v : fallback;
}

static void button_cb(lv_event_t *e) {
	int i = (int)(intptr_t)lv_event_get_user_data(e);
	if (i >= 0 && i < BUTTONS && button_actions[i]) {
		button_actions[i]();
	}
}

static void veil_cb(lv_event_t *e) { (void)e; }

static void close_card(void) {
	if (ota_timer) {
		lv_timer_pause(ota_timer);
	}
	if (veil) {
		lv_obj_set_hidden(veil, true);
	}
	if (holding_screen) {
		holding_screen = false;
		power_hold_screen_on(false);
	}
}

static void set_button(int i, const char *text, bool accent, action_fn action) {
	lv_obj_t *btn = buttons[i];
	lv_obj_remove_style(btn, &theme_style_switch, 0);
	lv_obj_remove_local_style_prop(btn, LV_STYLE_BG_COLOR, 0);
	lv_obj_remove_local_style_prop(btn, LV_STYLE_BG_OPA, 0);
	if (accent) {
		lv_obj_set_style_bg_color(btn, theme()->accent, 0);
		lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
	} else {
		lv_obj_add_style(btn, &theme_style_switch, 0);
	}
	lv_label_set_text(button_labels[i], text);
	lv_obj_set_style_text_color(button_labels[i], accent ? theme_on_accent() : theme()->text_primary, 0);
	theme_glass_action_button(btn, accent);
	button_actions[i] = action;
	lv_obj_set_hidden(btn, false);
}

static void hide_button(int i) {
	button_actions[i] = NULL;
	lv_obj_set_hidden(buttons[i], true);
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
	firmware_update_start();
}

static void show_chooser(void);
static void show_sd_picker(void);

static void confirm_sd_install(void) {
	close_card();
	lv_async_call(sd_install_async, NULL);
}

static void sd_item_cb(lv_event_t *e) {
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx < 0 || idx >= sd_upt_count) return;
	snprintf(selected_upt, sizeof(selected_upt), "%s", sd_upts[idx]);
	const char *base = strrchr(selected_upt, '/');
	base = base ? base + 1 : selected_upt;

	lv_obj_set_hidden(list_box, true);
	lv_obj_set_hidden(prog_bar, true);
	char msg[256];
	snprintf(msg, sizeof(msg), "%s\n\n%s", base,
			 t_or("system_update_sd_confirm", "Install this firmware? The device will reboot into Recovery."));
	lv_label_set_text(body_label, msg);
	lv_obj_set_hidden(body_label, false);

	set_button(0, t_or("system_update_install_now", "Install Now"), true, confirm_sd_install);
	set_button(1, t_or("back", "Back"), false, show_sd_picker);
	hide_button(2);
}

static void show_sd_picker(void) {
	if (ota_timer) lv_timer_pause(ota_timer);
	lv_obj_clean(list_box);
	lv_obj_set_hidden(prog_bar, true);
	lv_label_set_text(title_label, t_or("system_update_pick_sd", "Choose .upt from microSD"));

	sd_upt_count = firmware_list_sd_upts(sd_upts, MAX_SD_UPTS);
	if (sd_upt_count <= 0) {
		lv_obj_set_hidden(list_box, true);
		lv_label_set_text(body_label, tr("system_update_file_missing"));
		lv_obj_set_hidden(body_label, false);
		set_button(0, t_or("back", "Back"), false, show_chooser);
		hide_button(1);
		hide_button(2);
		return;
	}

	lv_obj_set_hidden(body_label, true);
	lv_obj_set_hidden(list_box, false);
	for (int i = 0; i < sd_upt_count; i++) {
		const char *base = strrchr(sd_upts[i], '/');
		base = base ? base + 1 : sd_upts[i];
		struct stat st;
		double mb = (stat(sd_upts[i], &st) == 0) ? (double)st.st_size / (1024.0 * 1024.0) : 0.0;
		char line[128];
		snprintf(line, sizeof(line), "%s (%.1f MB)", base, mb);

		lv_obj_t *btn = lv_btn_create(list_box);
		lv_obj_set_width(btn, lv_pct(100));
		lv_obj_set_height(btn, LV_SIZE_CONTENT);
		lv_obj_set_style_min_height(btn, bp_pick(38, 52), 0);
		lv_obj_set_style_pad_ver(btn, 8, 0);
		lv_obj_set_style_pad_hor(btn, 10, 0);
		lv_obj_set_style_radius(btn, 10, 0);
		lv_obj_add_style(btn, &theme_style_switch, 0);
		lv_obj_add_event_cb(btn, sd_item_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *lbl = lv_label_create(btn);
		lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
		lv_obj_set_width(lbl, lv_pct(100));
		lv_label_set_text(lbl, line);
		lv_obj_set_style_text_font(lbl, &font_ui_18, 0);
		lv_obj_set_style_text_color(lbl, theme()->text_primary, 0);
	}
	set_button(0, t_or("back", "Back"), false, show_chooser);
	hide_button(1);
	hide_button(2);
}

static void ota_cancel_and_back(void) {
	ota_cancel();
	ota_acknowledge();
	show_chooser();
}

static void ota_dl_clicked(void) {
	if (!ota_download_start()) {
		return;
	}
	ota_is_downloading = true;
	lv_obj_set_hidden(list_box, true);
	lv_bar_set_value(prog_bar, 0, LV_ANIM_OFF);
	lv_obj_set_hidden(prog_bar, false);
	lv_label_set_text(body_label, t_or("system_update_ota_downloading", "Downloading firmware..."));
	lv_obj_set_hidden(body_label, false);
	set_button(0, tr("cancel"), false, ota_cancel_and_back);
	hide_button(1);
	hide_button(2);
	if (ota_timer) lv_timer_resume(ota_timer);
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
		char msg[128];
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

	lv_timer_pause(ota_timer);
	lv_obj_set_hidden(prog_bar, true);
	ota_result_t r = ota_result();
	if (ota_is_downloading && r == OTA_OK) {
		ota_acknowledge();
		close_card();
		lv_async_call(ota_install_async, NULL);
		return;
	}
	if (!ota_is_downloading && r == OTA_OK) {
		const ota_release_t *rel = ota_release();
		char msg[512];
		snprintf(msg, sizeof(msg), "%s (%s)\n%.1f MB\n\n%.280s",
				 rel->name[0] ? rel->name : rel->tag, rel->tag,
				 (double)rel->size / (1024.0 * 1024.0),
				 rel->notes);
		lv_label_set_text(body_label, msg);
		lv_obj_set_hidden(body_label, false);
		set_button(0, t_or("system_update_ota_download", "Download & Install"), true, ota_dl_clicked);
		set_button(1, t_or("back", "Back"), false, ota_cancel_and_back);
		hide_button(2);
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
	lv_label_set_text(body_label, err_txt);
	lv_obj_set_hidden(body_label, false);
	set_button(0, t_or("back", "Back"), false, show_chooser);
	set_button(1, tr("cancel"), false, close_card);
	hide_button(2);
}

static void ota_clicked(void) {
	ota_is_downloading = false;
	lv_obj_set_hidden(list_box, true);
	lv_obj_set_hidden(prog_bar, true);
	lv_label_set_text(title_label, t_or("system_update_ota", "OTA Update (V3 Blade Nii)"));
	lv_label_set_text(body_label, t_or("system_update_ota_checking", "Checking GitHub releases..."));
	lv_obj_set_hidden(body_label, false);
	set_button(0, tr("cancel"), false, ota_cancel_and_back);
	hide_button(1);
	hide_button(2);
	if (!ota_check_start()) {
		lv_label_set_text(body_label, t_or("system_update_ota_failed", "Could not check or download update."));
		set_button(0, t_or("back", "Back"), false, show_chooser);
		return;
	}
	if (ota_timer) lv_timer_resume(ota_timer);
}

static void show_chooser(void) {
	if (ota_timer) lv_timer_pause(ota_timer);
	lv_obj_set_hidden(list_box, true);
	lv_obj_set_hidden(prog_bar, true);
	lv_label_set_text(title_label, tr("system_update_firmware"));
	const char *ver = ota_installed_version();
	char sub[128];
	snprintf(sub, sizeof(sub), "%s", (ver && ver[0]) ? ver : "V3 Blade Nii");
	lv_label_set_text(body_label, sub);
	lv_obj_set_hidden(body_label, false);

	set_button(0, t_or("system_update_ota", "OTA Update (V3 Blade Nii)"), true, ota_clicked);
	set_button(1, t_or("system_update_pick_sd", "Choose .upt from microSD"), false, show_sd_picker);
	set_button(2, tr("cancel"), false, close_card);
}

static void build(void) {
	int32_t screen_w = lv_display_get_horizontal_resolution(lv_display_get_default());

	veil = lv_obj_create(lv_layer_top());
	lv_obj_set_size(veil, lv_pct(100), lv_pct(100));
	lv_obj_set_pos(veil, 0, 0);
	lv_obj_set_style_bg_color(veil, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(veil, LV_OPA_60, 0);
	lv_obj_set_style_border_width(veil, 0, 0);
	lv_obj_set_style_radius(veil, 0, 0);
	lv_obj_set_style_pad_all(veil, 0, 0);
	lv_obj_set_scrollable(veil, false);
	lv_obj_set_hidden(veil, true);
	lv_obj_add_event_cb(veil, veil_cb, LV_EVENT_CLICKED, NULL);

	card = lv_obj_create(veil);
	lv_obj_set_width(card, CARD_W < screen_w - 32 ? CARD_W : screen_w - 32);
	lv_obj_set_height(card, LV_SIZE_CONTENT);
	lv_obj_set_style_max_height(card, lv_pct(84), 0);
	lv_obj_center(card);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, bp_pick(14, 18), 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, bp_pick(12, 20), 0);
	lv_obj_set_style_pad_gap(card, bp_pick(8, 12), 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	title_label = lv_label_create(card);
	lv_label_set_long_mode(title_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(title_label, lv_pct(100));
	lv_obj_add_style(title_label, &theme_style_text, 0);
	lv_obj_set_style_text_font(title_label, &font_ui_24, 0);
	lv_obj_set_style_text_align(title_label, LV_TEXT_ALIGN_CENTER, 0);

	body_label = lv_label_create(card);
	lv_label_set_long_mode(body_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(body_label, lv_pct(100));
	lv_obj_add_style(body_label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(body_label, &font_ui_18, 0);
	lv_obj_set_style_text_align(body_label, LV_TEXT_ALIGN_CENTER, 0);

	prog_bar = lv_bar_create(card);
	lv_obj_set_width(prog_bar, lv_pct(100));
	lv_obj_set_height(prog_bar, 10);
	lv_bar_set_range(prog_bar, 0, 100);
	lv_obj_set_style_bg_color(prog_bar, lv_color_hex(0x334155), LV_PART_MAIN);
	lv_obj_set_style_bg_color(prog_bar, theme()->accent, LV_PART_INDICATOR);
	lv_obj_set_hidden(prog_bar, true);

	list_box = lv_obj_create(card);
	lv_obj_set_width(list_box, lv_pct(100));
	lv_obj_set_height(list_box, LV_SIZE_CONTENT);
	lv_obj_set_style_max_height(list_box, 180, 0);
	lv_obj_set_style_bg_opa(list_box, 0, 0);
	lv_obj_set_style_border_width(list_box, 0, 0);
	lv_obj_set_style_pad_all(list_box, 0, 0);
	lv_obj_set_style_pad_row(list_box, 6, 0);
	lv_obj_set_flex_flow(list_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_hidden(list_box, true);

	lv_obj_t *column = lv_obj_create(card);
	lv_obj_set_width(column, lv_pct(100));
	lv_obj_set_height(column, LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(column, 0, 0);
	lv_obj_set_style_border_width(column, 0, 0);
	lv_obj_set_style_pad_all(column, 0, 0);
	lv_obj_set_style_pad_gap(column, bp_pick(6, 10), 0);
	lv_obj_set_scrollable(column, false);
	lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);

	for (int i = 0; i < BUTTONS; i++) {
		lv_obj_t *btn = lv_btn_create(column);
		lv_obj_set_width(btn, lv_pct(100));
		lv_obj_set_height(btn, bp_pick(COMPACT_BUTTON_H, BUTTON_H));
		lv_obj_set_style_radius(btn, bp_pick(bp_tile_radius(), 12), 0);
		lv_obj_set_style_shadow_width(btn, 0, 0);
		lv_obj_add_event_cb(btn, button_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *label = lv_label_create(btn);
		lv_obj_set_style_text_font(label, &font_ui_20, 0);
		lv_obj_center(label);

		buttons[i] = btn;
		button_labels[i] = label;
	}

	ota_timer = lv_timer_create(ota_poll_cb, 200, NULL);
	lv_timer_pause(ota_timer);
}

void fwupdate_show(void) {
	if (!veil) {
		build();
	}
	show_chooser();
	theme_glass_dialog(card);
	lv_obj_set_hidden(veil, false);
	lv_obj_move_foreground(veil);
	if (!holding_screen) {
		holding_screen = true;
		power_hold_screen_on(true);
	}
}

void fwupdate_start_download(void) {
	if (!veil) {
		build();
	}
	theme_glass_dialog(card);
	lv_obj_set_hidden(veil, false);
	lv_obj_move_foreground(veil);
	if (!holding_screen) {
		holding_screen = true;
		power_hold_screen_on(true);
	}
	ota_dl_clicked();
}
