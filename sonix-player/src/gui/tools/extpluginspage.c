#include "extpluginspage.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "lvgl/lvgl.h"

#include "src/gui/fonts/fonts.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/homescreen.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/gui/library/pictureview.h"
#include "src/system/addons/extplugins.h"
#include "src/system/addons/sonix_plugin_api.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"
#include "src/system/device/sysinfo.h"
#include "src/system/device/system.h"
#include "src/system/playback/device_state.h"

lv_obj_t *extpluginspage_screen;

static gui_config_t *g_cfg;
static lv_obj_t *g_list;
static lv_obj_t *g_embedded_list;

/* ---- Host ABI bridge exposed to external microSD plugins ---- */

static void host_log(const char *tag, const char *fmt, ...) {
	va_list ap;
	fprintf(stderr, "[plugin:%s] ", tag ? tag : "ext");
	va_start(ap, fmt);
	vfprintf(stderr, fmt ? fmt : "", ap);
	va_end(ap);
	fputc('\n', stderr);
}

static bool host_audio_get_info(sonix_plugin_audio_info_t *out) {
	if (!out) return false;
	memset(out, 0, sizeof(*out));
	device_state_t st;
	device_state_get(&st);
	out->playing = (st.status == AUDIO_STATUS_PLAYING);
	out->paused = (st.status == AUDIO_STATUS_PAUSED);
	out->volume = device_state_get_volume_percent();
	out->position_ms = (int)(st.progress_current_secs * 1000.0);
	out->duration_ms = (int)(st.progress_total_secs * 1000.0);
	snprintf(out->title, sizeof(out->title), "%s", st.metadata.title);
	snprintf(out->artist, sizeof(out->artist), "%s", st.metadata.artist);
	snprintf(out->album, sizeof(out->album), "%s", st.metadata.album);
	snprintf(out->path, sizeof(out->path), "%s", st.current_file);
	return true;
}

static void host_audio_play_pause(void) {
	(void)device_state_toggle_play_pause();
}

static void host_audio_next(void) {
	(void)device_state_next(NULL, 0);
}

static void host_audio_prev(void) {
	(void)device_state_prev(NULL, 0);
}

static void host_audio_set_volume(int vol) {
	if (vol < 0) vol = 0;
	if (vol > 100) vol = 100;
	device_state_set_volume((long)vol);
}

static bool host_audio_play_file(const char *path) {
	if (!path || !path[0]) return false;
	device_state_play_file(path);
	return true;
}

static void *host_screen_create(void) {
	lv_obj_t *scr = lv_obj_create(NULL);
	if (scr) {
		lv_obj_add_style(scr, &theme_style_screen, 0);
		switcher_attach_back_gesture(scr);
	}
	return scr;
}

static void host_screen_switch(void *screen) {
	if (screen) switch_screen((lv_obj_t *)screen);
}

static void host_toast_info(const char *msg) {
	if (msg && msg[0]) toast_success(msg);
}

static void host_toast_error(const char *msg) {
	if (msg && msg[0]) toast_error(msg);
}

static void host_config_save(void) {
	(void)config_save();
}

static sonix_plugin_host_t g_host_api;

static void build_host_api(gui_config_t *cfg) {
	memset(&g_host_api, 0, sizeof(g_host_api));
	const char *ver = sysinfo_build_version();
	g_host_api.abi_version = SONIX_PLUGIN_ABI_VERSION;
	g_host_api.firmware_version = (ver && ver[0]) ? ver : "2.6.0";
	g_host_api.screen_width = cfg ? (int)cfg->screen_width : 320;
	g_host_api.screen_height = cfg ? (int)cfg->screen_height : 480;
	g_host_api.sd_root = storage_sd_root;
	g_host_api.log = host_log;
	g_host_api.config_get = config_get;
	g_host_api.config_set = config_set;
	g_host_api.config_save = host_config_save;
	g_host_api.tr = tr;
	g_host_api.toast_info = host_toast_info;
	g_host_api.toast_error = host_toast_error;
	g_host_api.audio_get_info = host_audio_get_info;
	g_host_api.audio_play_pause = host_audio_play_pause;
	g_host_api.audio_next = host_audio_next;
	g_host_api.audio_prev = host_audio_prev;
	g_host_api.audio_set_volume = host_audio_set_volume;
	g_host_api.audio_play_file = host_audio_play_file;
	g_host_api.screen_create = host_screen_create;
	g_host_api.screen_switch = host_screen_switch;
	g_host_api.screen_back = switcher_navigate_back;
	g_host_api.gui_post = gui_post;
	g_host_api.homescreen_set_subline = homescreen_set_plugin_subline;
	g_host_api.picture_open_file = pictureview_open;
}

/* ---- Manager UI (shared between standalone page and Settings -> Plugins tab) ---- */

static void refresh_all_lists(void) {
	if (g_list) extpluginspage_populate_list(g_list);
	if (g_embedded_list) extpluginspage_populate_list(g_embedded_list);
}

static void refresh_async(void *user) {
	(void)user;
	refresh_all_lists();
}

static void toggle_plugin_cb(lv_event_t *e) {
	lv_obj_t *sw = lv_event_get_target(e);
	const char *id = lv_obj_get_user_data(sw);
	if (!id) return;
	bool want = lv_obj_has_state(sw, LV_STATE_CHECKED);
	bool ok = extplugins_set_enabled(id, want);
	if (!ok && want) {
		toast_error("sd_plugins_error");
	} else {
		toast_success("sd_plugins_toggled");
	}
	gui_post(refresh_async, NULL);
}

static void toggle_autostart_cb(lv_event_t *e) {
	lv_obj_t *sw = lv_event_get_target(e);
	const char *id = lv_obj_get_user_data(sw);
	if (!id) return;
	bool want = lv_obj_has_state(sw, LV_STATE_CHECKED);
	if (!extplugins_set_autostart(id, want) && want) {
		toast_error("sd_plugins_error");
	}
	gui_post(refresh_async, NULL);
}

static void stop_plugin_cb(lv_event_t *e) {
	if (switcher_back_drag_active() || player_sheet_drag_active()) return;
	const char *id = lv_event_get_user_data(e);
	if (!id) return;
	if (extplugins_stop(id)) {
		toast_success("sd_plugins_stopped");
	}
	gui_post(refresh_async, NULL);
}

static void open_plugin_cb(lv_event_t *e) {
	if (switcher_back_drag_active() || player_sheet_drag_active()) return;
	const char *id = lv_event_get_user_data(e);
	if (!id) return;
	if (!extplugins_open(id)) {
		toast_error("sd_plugins_error");
	}
	gui_post(refresh_async, NULL);
}

static void rescan_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	extpluginspage_rescan_and_refresh();
}

static const char *state_label_key(extplugin_state_t st) {
	switch (st) {
		case EXTPLUGIN_LOADED: return "sd_plugins_loaded";
		case EXTPLUGIN_READY: return "sd_plugins_ready";
		case EXTPLUGIN_CRASHED: return "sd_plugins_crashed";
		case EXTPLUGIN_ERROR:
		case EXTPLUGIN_UNSUPPORTED: return "sd_plugins_error";
		default: return "sd_plugins_disabled";
	}
}

static lv_color_t state_color(extplugin_state_t st) {
	switch (st) {
		case EXTPLUGIN_LOADED: return lv_color_hex(0x22C55E);
		case EXTPLUGIN_READY: return lv_color_hex(0x38BDF8);
		case EXTPLUGIN_CRASHED: return lv_color_hex(0xEF4444);
		case EXTPLUGIN_ERROR:
		case EXTPLUGIN_UNSUPPORTED: return lv_color_hex(0xF59E0B);
		default: return theme()->text_secondary;
	}
}

void extpluginspage_populate_list(lv_obj_t *list) {
	if (!list) return;
	if (list != g_list) {
		g_embedded_list = list;
	}
	lv_obj_clean(list);

	lv_obj_t *warn = lv_obj_create(list);
	lv_obj_set_width(warn, lv_pct(100));
	lv_obj_set_height(warn, LV_SIZE_CONTENT);
	lv_obj_set_style_bg_color(warn, lv_color_hex(0x78350F), 0);
	lv_obj_set_style_bg_opa(warn, LV_OPA_30, 0);
	lv_obj_set_style_border_width(warn, 1, 0);
	lv_obj_set_style_border_color(warn, lv_color_hex(0xF59E0B), 0);
	lv_obj_set_style_border_opa(warn, LV_OPA_70, 0);
	lv_obj_set_style_radius(warn, 10, 0);
	lv_obj_set_style_pad_hor(warn, 10, 0);
	lv_obj_set_style_pad_ver(warn, 8, 0);
	lv_obj_set_scrollable(warn, false);

	lv_obj_t *wl = lv_label_create(warn);
	lv_label_set_text(wl, tr("sd_plugins_warning"));
	lv_label_set_long_mode(wl, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(wl, lv_pct(100));
	lv_obj_set_style_text_font(wl, &font_ui_14, 0);
	lv_obj_set_style_text_color(wl, lv_color_hex(0xFCD34D), 0);

	lv_obj_t *note = lv_label_create(list);
	lv_label_set_text(note, tr("sd_plugins_note"));
	lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(note, lv_pct(100));
	lv_obj_add_style(note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(note, &font_ui_14, 0);
	lv_obj_set_style_pad_hor(note, 6, 0);
	lv_obj_set_style_pad_bottom(note, 6, 0);

	int count = extplugins_count();
	if (count <= 0) {
		lv_obj_t *empty = lv_obj_create(list);
		lv_obj_set_width(empty, lv_pct(100));
		lv_obj_set_height(empty, LV_SIZE_CONTENT);
		lv_obj_add_style(empty, &theme_style_card, 0);
		lv_obj_set_style_radius(empty, 12, 0);
		lv_obj_set_style_pad_all(empty, 16, 0);
		lv_obj_set_style_border_width(empty, 0, 0);
		lv_obj_set_scrollable(empty, false);

		lv_obj_t *el = lv_label_create(empty);
		lv_label_set_text(el, tr("sd_plugins_empty"));
		lv_label_set_long_mode(el, LV_LABEL_LONG_WRAP);
		lv_obj_set_width(el, lv_pct(100));
		lv_obj_add_style(el, &theme_style_text_dim, 0);
		lv_obj_set_style_text_font(el, &font_ui_16, 0);
		lv_obj_set_style_text_align(el, LV_TEXT_ALIGN_CENTER, 0);
		return;
	}

	for (int i = 0; i < count; i++) {
		const extplugin_entry_t *p = extplugins_at(i);
		if (!p) continue;

		lv_obj_t *card = lv_obj_create(list);
		lv_obj_set_width(card, lv_pct(100));
		lv_obj_set_height(card, LV_SIZE_CONTENT);
		lv_obj_add_style(card, &theme_style_card, 0);
		lv_obj_set_style_radius(card, 12, 0);
		lv_obj_set_style_border_width(card, 0, 0);
		lv_obj_set_style_pad_all(card, 12, 0);
		lv_obj_set_style_pad_row(card, 6, 0);
		lv_obj_set_scrollable(card, false);
		lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);

		/* Top row: Name + Version + Enable switch */
		lv_obj_t *top = lv_obj_create(card);
		lv_obj_remove_style_all(top);
		lv_obj_set_width(top, lv_pct(100));
		lv_obj_set_height(top, LV_SIZE_CONTENT);
		lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
		lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

		char title_buf[96];
		snprintf(title_buf, sizeof(title_buf), "%s v%s", p->name, p->version);
		lv_obj_t *tl = lv_label_create(top);
		lv_label_set_text(tl, title_buf);
		lv_label_set_long_mode(tl, LV_LABEL_LONG_DOT);
		lv_obj_set_flex_grow(tl, 1);
		lv_obj_add_style(tl, &theme_style_text, 0);
		lv_obj_set_style_text_font(tl, &font_ui_18, 0);

		lv_obj_t *sw = lv_switch_create(top);
		lv_obj_set_size(sw, 44, 24);
		theme_apply_switch(sw);
		if (p->enabled) lv_obj_add_state(sw, LV_STATE_CHECKED);
		lv_obj_set_user_data(sw, (void *)p->id);
		lv_obj_add_event_cb(sw, toggle_plugin_cb, LV_EVENT_VALUE_CHANGED, NULL);

		/* Author & description */
		if (p->author[0] || p->description[0]) {
			char desc_buf[224];
			if (p->author[0] && p->description[0]) {
				snprintf(desc_buf, sizeof(desc_buf), "%s — %s", p->author, p->description);
			} else {
				snprintf(desc_buf, sizeof(desc_buf), "%s", p->description[0] ? p->description : p->author);
			}
			lv_obj_t *dl = lv_label_create(card);
			lv_label_set_text(dl, desc_buf);
			lv_label_set_long_mode(dl, LV_LABEL_LONG_WRAP);
			lv_obj_set_width(dl, lv_pct(100));
			lv_obj_add_style(dl, &theme_style_text_dim, 0);
			lv_obj_set_style_text_font(dl, &font_ui_14, 0);
		}

		/* Autostart toggle row (device priority; default lazy / off) */
		if (p->enabled) {
			lv_obj_t *arow = lv_obj_create(card);
			lv_obj_remove_style_all(arow);
			lv_obj_set_width(arow, lv_pct(100));
			lv_obj_set_height(arow, LV_SIZE_CONTENT);
			lv_obj_set_flex_flow(arow, LV_FLEX_FLOW_ROW);
			lv_obj_set_flex_align(arow, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
			lv_obj_set_style_pad_top(arow, 2, 0);

			lv_obj_t *al = lv_label_create(arow);
			lv_label_set_text(al, tr("sd_plugins_autostart"));
			lv_label_set_long_mode(al, LV_LABEL_LONG_WRAP);
			lv_obj_set_flex_grow(al, 1);
			lv_obj_add_style(al, &theme_style_text_dim, 0);
			lv_obj_set_style_text_font(al, &font_ui_14, 0);

			lv_obj_t *asw = lv_switch_create(arow);
			lv_obj_set_size(asw, 38, 22);
			theme_apply_switch(asw);
			if (p->autostart) lv_obj_add_state(asw, LV_STATE_CHECKED);
			lv_obj_set_user_data(asw, (void *)p->id);
			lv_obj_add_event_cb(asw, toggle_autostart_cb, LV_EVENT_VALUE_CHANGED, NULL);
		}

		/* Bottom row: Status badge + Stop/Open buttons */
		lv_obj_t *bot = lv_obj_create(card);
		lv_obj_remove_style_all(bot);
		lv_obj_set_width(bot, lv_pct(100));
		lv_obj_set_height(bot, LV_SIZE_CONTENT);
		lv_obj_set_flex_flow(bot, LV_FLEX_FLOW_ROW);
		lv_obj_set_flex_align(bot, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
		lv_obj_set_style_pad_column(bot, 6, 0);

		char status_buf[180];
		if (p->error[0]) {
			snprintf(status_buf, sizeof(status_buf), "%s: %s",
					 tr(state_label_key(p->state)),
					 strcmp(p->error, "sd_plugins_wasm_unsupported") == 0 ? tr(p->error) : p->error);
		} else {
			snprintf(status_buf, sizeof(status_buf), "%s", tr(state_label_key(p->state)));
		}
		lv_obj_t *sl = lv_label_create(bot);
		lv_label_set_text(sl, status_buf);
		lv_label_set_long_mode(sl, LV_LABEL_LONG_WRAP);
		lv_obj_set_flex_grow(sl, 1);
		lv_obj_set_style_text_font(sl, &font_ui_14, 0);
		lv_obj_set_style_text_color(sl, state_color(p->state), 0);

		if (p->state == EXTPLUGIN_LOADED) {
			lv_obj_t *sbtn = lv_btn_create(bot);
			lv_obj_set_size(sbtn, LV_SIZE_CONTENT, 30);
			lv_obj_set_style_pad_hor(sbtn, 10, 0);
			lv_obj_set_style_radius(sbtn, LV_RADIUS_CIRCLE, 0);
			lv_obj_set_style_bg_color(sbtn, lv_color_hex(0x7F1D1D), 0);
			lv_obj_set_style_bg_opa(sbtn, LV_OPA_80, 0);
			lv_obj_set_style_border_width(sbtn, 1, 0);
			lv_obj_set_style_border_color(sbtn, lv_color_hex(0xEF4444), 0);
			lv_obj_set_style_shadow_width(sbtn, 0, 0);
			lv_obj_add_event_cb(sbtn, stop_plugin_cb, LV_EVENT_CLICKED, (void *)p->id);
			lv_obj_t *sbl = lv_label_create(sbtn);
			lv_label_set_text(sbl, tr("sd_plugins_stop"));
			lv_obj_set_style_text_font(sbl, &font_ui_14, 0);
			lv_obj_set_style_text_color(sbl, lv_color_hex(0xFECACA), 0);
			lv_obj_center(sbl);
		}

		if (p->state == EXTPLUGIN_READY || (p->state == EXTPLUGIN_LOADED && p->has_open)) {
			lv_obj_t *btn = lv_btn_create(bot);
			lv_obj_set_size(btn, LV_SIZE_CONTENT, 30);
			lv_obj_set_style_pad_hor(btn, 14, 0);
			lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
			lv_obj_set_style_bg_color(btn, theme()->accent, 0);
			lv_obj_set_style_border_width(btn, 0, 0);
			lv_obj_set_style_shadow_width(btn, 0, 0);
			lv_obj_add_event_cb(btn, open_plugin_cb, LV_EVENT_CLICKED, (void *)p->id);
			lv_obj_t *bl = lv_label_create(btn);
			lv_label_set_text(bl, tr("sd_plugins_open"));
			lv_obj_set_style_text_font(bl, &font_ui_14, 0);
			lv_obj_set_style_text_color(bl, theme_on_accent(), 0);
			lv_obj_center(bl);
		}
	}
}

void extpluginspage_refresh_all(void) {
	refresh_all_lists();
}

void extpluginspage_rescan_and_refresh(void) {
	extplugins_rescan();
	refresh_all_lists();
	toast_success("sd_plugins_rescan");
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	if (g_list) extpluginspage_populate_list(g_list);
}

void extpluginspage_init(gui_config_t *cfg) {
	g_cfg = cfg;
	build_host_api(cfg);
	extplugins_init(&g_host_api);

	lv_obj_add_style(extpluginspage_screen, &theme_style_screen, 0);
	g_list = settingsrow_page(extpluginspage_screen, cfg, "sd_plugins");
	settingsrow_title_corner_slots(settingsrow_page_title(extpluginspage_screen), cfg, 2);

	lv_obj_t *rescan_btn = lv_btn_create(extpluginspage_screen);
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

	player_sheet_attach_drag(g_list, true);
	lv_obj_add_event_cb(extpluginspage_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_attach_back_gesture(extpluginspage_screen);
	extpluginspage_populate_list(g_list);
}
