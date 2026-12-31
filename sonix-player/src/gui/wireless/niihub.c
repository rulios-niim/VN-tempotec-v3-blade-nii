#include "niihub.h"

#include <stdio.h>
#include <string.h>

#if defined(HOST_BUILD) && !defined(__EMSCRIPTEN__)
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#endif

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/gui/wireless/nii_icon.h"
#include "src/gui/wireless/wifisettings.h"
#include "src/system/core/lang.h"
#include "src/system/net/wifi.h"
#include "src/system/remote/sonixlink.h"

#define NIIHUB_POLL_MS 1000

lv_obj_t *niihub_screen;

static lv_obj_t *toggle;
static lv_obj_t *allow_control_toggle;
static lv_obj_t *brand_img;
static lv_obj_t *ip_label;
static lv_obj_t *qr_box;
static lv_obj_t *qr_code;
static lv_obj_t *url_label;
static lv_obj_t *code_label;
static lv_obj_t *status_label;
static lv_obj_t *wifi_row;
static lv_timer_t *page_timer;
static char last_qr_url[160];

static void show(lv_obj_t *obj) { if (obj) lv_obj_set_hidden(obj, false); }
static void hide(lv_obj_t *obj) { if (obj) lv_obj_set_hidden(obj, true); }

static const char *t_or(const char *key, const char *fallback) {
	const char *v = tr(key);
	return (v && v[0] && strcmp(v, key) != 0) ? v : fallback;
}

static bool current_device_ip(char *out, size_t out_sz) {
	wifi_status_t wst;
	wifi_get_status(&wst);
	if (wst.state == WIFI_STATE_CONNECTED && wst.ip[0] != '\0') {
		snprintf(out, out_sz, "%s", wst.ip);
		return true;
	}
#if defined(HOST_BUILD) && !defined(__EMSCRIPTEN__)
	struct ifaddrs *ifaddr = NULL;
	if (getifaddrs(&ifaddr) == 0) {
		for (struct ifaddrs *ifa = ifaddr; ifa; ifa = ifa->ifa_next) {
			if (!ifa->ifa_addr || ifa->ifa_addr->sa_family != AF_INET) continue;
			if ((ifa->ifa_flags & IFF_LOOPBACK) || !(ifa->ifa_flags & IFF_UP)) continue;
			struct sockaddr_in *sin = (struct sockaddr_in *)ifa->ifa_addr;
			if (inet_ntop(AF_INET, &sin->sin_addr, out, (socklen_t)out_sz)) {
				freeifaddrs(ifaddr);
				return true;
			}
		}
		freeifaddrs(ifaddr);
	}
	snprintf(out, out_sz, "%s", "127.0.0.1");
	return true;
#else
	out[0] = '\0';
	return false;
#endif
}

static void refresh(void) {
	bool on = niihub_get_enabled();
	bool allow_ctrl = sonixlink_get_allow_control();
	if (toggle) {
		if (on) lv_obj_add_state(toggle, LV_STATE_CHECKED);
		else lv_obj_remove_state(toggle, LV_STATE_CHECKED);
	}
	if (allow_control_toggle) {
		if (allow_ctrl) lv_obj_add_state(allow_control_toggle, LV_STATE_CHECKED);
		else lv_obj_remove_state(allow_control_toggle, LV_STATE_CHECKED);
	}

	bool wifi_ok = wifi_available();
#if defined(HOST_BUILD) && !defined(__EMSCRIPTEN__)
	wifi_ok = true;
#endif
	if (!wifi_ok) {
		lv_label_set_text(status_label, t_or("nii_hub_needs_wifi", "Connect to Wi-Fi to use Nii Web Hub."));
		show(wifi_row);
		hide(ip_label);
		hide(qr_box);
		hide(url_label);
		hide(code_label);
		show(brand_img);
		return;
	}
	hide(wifi_row);

	if (!on) {
		hide(ip_label);
		hide(qr_box);
		hide(url_label);
		hide(code_label);
		show(brand_img);
		lv_label_set_text(status_label, t_or("nii_hub_waiting", "Turn on Nii to control your V3 Blade Nii from any browser."));
		return;
	}

	char ip[64] = "";
	bool have_ip = current_device_ip(ip, sizeof(ip));
	if (have_ip && ip_label) {
		char buf[128];
		snprintf(buf, sizeof(buf), "http://%s:%d", ip, SONIXLINK_PORT);
		lv_label_set_text(ip_label, buf);
		lv_obj_set_style_text_color(ip_label, theme()->accent, 0);
		show(ip_label);
	} else {
		hide(ip_label);
	}

	char code[16] = "";
	if (allow_ctrl) {
		sonixlink_get_code(code, sizeof(code));
	}
	if (code_label) {
		if (allow_ctrl && code[0]) {
			char cbuf[96];
			const char *fmt = t_or("nii_hub_pairing_code", "Code: %s");
			snprintf(cbuf, sizeof(cbuf), fmt, code);
			lv_label_set_text(code_label, cbuf);
			lv_obj_set_style_text_color(code_label, theme()->text_primary, 0);
			show(code_label);
		} else {
			lv_label_set_text(code_label, t_or("nii_hub_view_only_note", "View-only mode"));
			lv_obj_set_style_text_color(code_label, theme()->text_secondary, 0);
			show(code_label);
		}
	}

	if (have_ip && qr_box && qr_code && url_label) {
		char url[96], qr_payload[144];
		snprintf(url, sizeof(url), "http://%s:%d", ip, SONIXLINK_PORT);
		if (allow_ctrl && code[0]) {
			snprintf(qr_payload, sizeof(qr_payload), "%s/#%s", url, code);
		} else {
			snprintf(qr_payload, sizeof(qr_payload), "%s", url);
		}
		if (strcmp(last_qr_url, qr_payload) != 0) {
			snprintf(last_qr_url, sizeof(last_qr_url), "%s", qr_payload);
			lv_qrcode_update(qr_code, qr_payload, (uint32_t)strlen(qr_payload));
		}
		char hint[192];
		snprintf(hint, sizeof(hint), "%s\n%s", url, t_or("nii_hub_web_qr_hint", "Scan QR or open in browser"));
		lv_label_set_text(url_label, hint);
		lv_obj_set_style_text_color(url_label, theme()->accent, 0);
		hide(brand_img);
		show(qr_box);
		show(url_label);
	} else {
		hide(qr_box);
		hide(url_label);
		show(brand_img);
	}

	lv_label_set_text(status_label, t_or("nii_hub_running", "Nii Web Hub is running"));
}

static void poll_cb(lv_timer_t *timer) {
	(void)timer;
	refresh();
}

static void toggle_changed_cb(lv_event_t *e) {
	(void)e;
	bool on = toggle && lv_obj_has_state(toggle, LV_STATE_CHECKED);
	niihub_set_enabled(on);
	last_qr_url[0] = '\0';
	refresh();
}

static void allow_control_changed_cb(lv_event_t *e) {
	(void)e;
	bool allow = allow_control_toggle && lv_obj_has_state(allow_control_toggle, LV_STATE_CHECKED);
	sonixlink_set_allow_control(allow);
	last_qr_url[0] = '\0';
	refresh();
}

static void restore_webui_cb(lv_event_t *e) {
	(void)e;
	if (sonixlink_restore_web_ui()) {
		toast_success("sonixlink_webui_restored");
	} else {
		toast_plain("sonixlink_webui_rom_only");
	}
}

static void wifi_row_cb(lv_event_t *e) {
	(void)e;
	switch_screen(wifisettings_screen);
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	refresh();
	if (page_timer) {
		lv_timer_resume(page_timer);
		lv_timer_ready(page_timer);
	}
}

static void screen_unloaded_cb(lv_event_t *e) {
	(void)e;
	if (page_timer) {
		lv_timer_pause(page_timer);
	}
}

void niihub_page_init(gui_config_t *cfg) {
	const bool compact = cfg->screen_width < 360;
	lv_obj_t *container = settingsrow_page(niihub_screen, cfg, "nii_hub");

	settingsrow_toggle(container, "nii_hub_enable", &toggle, toggle_changed_cb);
	settingsrow_toggle(container, "nii_hub_allow_control", &allow_control_toggle, allow_control_changed_cb);
	settingsrow_add(container, "nii_hub_restore_webui", NULL, restore_webui_cb, NULL);

	ip_label = lv_label_create(container);
	lv_obj_set_width(ip_label, lv_pct(100));
	lv_label_set_long_mode(ip_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_style_text_font(ip_label, &font_ui_16, 0);
	lv_obj_set_style_text_color(ip_label, theme()->accent, 0);
	lv_obj_set_style_text_align(ip_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_margin_top(ip_label, 4, 0);
	lv_label_set_text(ip_label, "");
	hide(ip_label);

	brand_img = lv_image_create(container);
	lv_image_set_src(brand_img, &icon_nii_menu);
	int icon_sz = compact ? 96 : 128;
	int source_side = LV_MAX((int)icon_nii_menu.header.w, (int)icon_nii_menu.header.h);
	lv_obj_set_size(brand_img, icon_sz, icon_sz);
	lv_image_set_inner_align(brand_img, LV_IMAGE_ALIGN_CENTER);
	if (source_side > 0) {
		lv_image_set_scale(brand_img, (uint32_t)(LV_SCALE_NONE * icon_sz / source_side));
	}
	lv_obj_set_style_margin_top(brand_img, compact ? 14 : 24, 0);

	qr_box = lv_obj_create(container);
	lv_obj_remove_style_all(qr_box);
	int qr_sz = compact ? 140 : 164;
	lv_obj_set_size(qr_box, qr_sz + 16, qr_sz + 16);
	lv_obj_set_style_bg_color(qr_box, lv_color_white(), 0);
	lv_obj_set_style_bg_opa(qr_box, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(qr_box, 14, 0);
	lv_obj_set_style_margin_top(qr_box, compact ? 10 : 16, 0);
	qr_code = lv_qrcode_create(qr_box);
	lv_qrcode_set_size(qr_code, qr_sz);
	lv_qrcode_set_dark_color(qr_code, lv_color_black());
	lv_qrcode_set_light_color(qr_code, lv_color_white());
	lv_obj_center(qr_code);
	hide(qr_box);

	url_label = lv_label_create(container);
	lv_obj_set_width(url_label, lv_pct(100));
	lv_label_set_long_mode(url_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_style_text_font(url_label, &font_ui_14, 0);
	lv_obj_set_style_text_color(url_label, theme()->accent, 0);
	lv_obj_set_style_text_align(url_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_margin_top(url_label, 6, 0);
	lv_label_set_text(url_label, "");
	hide(url_label);

	code_label = lv_label_create(container);
	lv_obj_set_width(code_label, lv_pct(100));
	lv_label_set_long_mode(code_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_style_text_font(code_label, &font_ui_20, 0);
	lv_obj_set_style_text_color(code_label, theme()->text_primary, 0);
	lv_obj_set_style_text_align(code_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_margin_top(code_label, 6, 0);
	lv_label_set_text(code_label, "");
	hide(code_label);

	status_label = lv_label_create(container);
	lv_obj_set_width(status_label, lv_pct(100));
	lv_label_set_long_mode(status_label, LV_LABEL_LONG_WRAP);
	lv_obj_add_style(status_label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(status_label, &font_ui_16, 0);
	lv_obj_set_style_text_align(status_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_margin_top(status_label, compact ? 8 : 16, 0);

	wifi_row = settingsrow_add(container, "wi_fi", NULL, wifi_row_cb, NULL);
	hide(wifi_row);

	page_timer = lv_timer_create(poll_cb, NIIHUB_POLL_MS, NULL);
	lv_timer_pause(page_timer);

	lv_obj_add_event_cb(niihub_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(niihub_screen, screen_unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
	switcher_attach_back_gesture(niihub_screen);

	refresh();
}
