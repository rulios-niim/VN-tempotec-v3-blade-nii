/*
 * Hello Plugin - Minimal Example for V3 Blade Nii (External microSD Plugin ABI v1)
 *
 * Copy plugin.ini + compiled plugin.so to:
 *   <microSD>/Plugins/hello_plugin/
 *
 * Open "SD Plugins" on the TempoTec V3 Blaze (More -> SD Plugins, or
 * Settings -> Plugins -> SD Plugins), toggle it ON, then tap Open.
 */

#include <stdio.h>
#include <stdlib.h>

#include "sonix_plugin_api.h"

/* Set USE_LVGL=1 when compiling with LVGL 9.6.0 headers for custom UI widgets. */
#ifndef USE_LVGL
#define USE_LVGL 0
#endif

#if USE_LVGL
#include "lvgl/lvgl.h"
#endif

static const sonix_plugin_host_t *g_host = NULL;
static int g_open_count = 0;

#if USE_LVGL
static lv_obj_t *g_screen = NULL;
static lv_obj_t *g_status_lbl = NULL;

static void back_btn_cb(lv_event_t *e) {
	(void)e;
	if (g_host && g_host->screen_back) g_host->screen_back();
}

static void toggle_play_cb(lv_event_t *e) {
	(void)e;
	if (g_host && g_host->audio_play_pause) g_host->audio_play_pause();
}

static void refresh_status_label(void) {
	if (!g_status_lbl || !g_host || !g_host->audio_get_info) return;
	sonix_plugin_audio_info_t info;
	if (!g_host->audio_get_info(&info)) return;
	char buf[256];
	snprintf(buf, sizeof(buf),
			 "FW: %s\nOpened: %d times\nTrack: %s\nArtist: %s\nVol: %d%% (%s)",
			 g_host->firmware_version ? g_host->firmware_version : "?",
			 g_open_count,
			 info.title[0] ? info.title : "(none)",
			 info.artist[0] ? info.artist : "(unknown)",
			 info.volume,
			 info.playing ? "Playing" : (info.paused ? "Paused" : "Stopped"));
	lv_label_set_text(g_status_lbl, buf);
}
#endif

static bool hello_init(const sonix_plugin_host_t *host) {
	g_host = host;
	if (!host || host->abi_version != SONIX_PLUGIN_ABI_VERSION) {
		return false;
	}
	const char *saved = host->config_get("hello_plugin", "open_count", "0");
	g_open_count = saved ? atoi(saved) : 0;
	host->log("hello_plugin", "Initialized on FW %s (%dx%d), open_count=%d",
			  host->firmware_version ? host->firmware_version : "?",
			  host->screen_width, host->screen_height, g_open_count);
	return true;
}

static void hello_open(void) {
	if (!g_host) return;
	g_open_count++;
	char num[16];
	snprintf(num, sizeof(num), "%d", g_open_count);
	g_host->config_set("hello_plugin", "open_count", num);
	g_host->config_save();

#if USE_LVGL
	if (!g_screen && g_host->screen_create) {
		g_screen = (lv_obj_t *)g_host->screen_create();
		lv_obj_set_flex_flow(g_screen, LV_FLEX_FLOW_COLUMN);
		lv_obj_set_flex_align(g_screen, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
		lv_obj_set_style_pad_all(g_screen, 20, 0);
		lv_obj_set_style_pad_row(g_screen, 14, 0);

		lv_obj_t *title = lv_label_create(g_screen);
		lv_label_set_text(title, "Hello Plugin (ABI v1)");

		g_status_lbl = lv_label_create(g_screen);
		lv_label_set_long_mode(g_status_lbl, LV_LABEL_LONG_WRAP);
		lv_obj_set_width(g_status_lbl, lv_pct(100));

		lv_obj_t *play_btn = lv_btn_create(g_screen);
		lv_obj_add_event_cb(play_btn, toggle_play_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_t *pl = lv_label_create(play_btn);
		lv_label_set_text(pl, "Play / Pause");
		lv_obj_center(pl);

		lv_obj_t *back_btn = lv_btn_create(g_screen);
		lv_obj_add_event_cb(back_btn, back_btn_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_t *bl = lv_label_create(back_btn);
		lv_label_set_text(bl, "Back");
		lv_obj_center(bl);
	}
	if (g_screen && g_host->screen_switch) {
		refresh_status_label();
		g_host->screen_switch(g_screen);
		return;
	}
#endif

	/* Pure-ABI mode (no LVGL headers required): show live track info as a toast. */
	sonix_plugin_audio_info_t info;
	char msg[200];
	if (g_host->audio_get_info && g_host->audio_get_info(&info) && info.title[0]) {
		snprintf(msg, sizeof(msg), "Hello #%d · %s (%d%%)", g_open_count, info.title, info.volume);
	} else {
		snprintf(msg, sizeof(msg), "Hello Plugin opened #%d!", g_open_count);
	}
	g_host->toast_info(msg);
}

static void hello_deinit(void) {
	if (g_host) {
		g_host->log("hello_plugin", "Unloaded cleanly");
	}
#if USE_LVGL
	if (g_screen) {
		lv_obj_delete(g_screen);
		g_screen = NULL;
		g_status_lbl = NULL;
	}
#endif
	g_host = NULL;
}

static const sonix_plugin_info_t g_info = {
	.abi_version = SONIX_PLUGIN_ABI_VERSION,
	.id = "hello_plugin",
	.name = "Hello Plugin",
	.version = "1.0.0",
	.author = "V3 Blade Nii SDK",
	.description = "Minimal example microSD plugin using Sonix Plugin ABI v1.",
	.on_init = hello_init,
	.on_open = hello_open,
	.on_deinit = hello_deinit,
};

const sonix_plugin_info_t *sonix_plugin_register(void) {
	return &g_info;
}
