#include "ota_auto.h"

#ifdef __EMSCRIPTEN__

void ota_auto_init(void) {}
void ota_auto_link_online(void) {}
void ota_auto_release_taken(void) {}
bool ota_auto_enabled(void) { return false; }
void ota_auto_set_enabled(bool on) { (void)on; }
bool ota_auto_has_pending(char *tag_out, size_t tag_sz, char *name_out, size_t name_sz) {
	(void)tag_out;
	(void)tag_sz;
	(void)name_out;
	(void)name_sz;
	return false;
}
void ota_auto_dismiss_pending(void) {}
void ota_auto_open_pending(void) {}

#else

#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "lvgl/lvgl.h"

#include "src/gui/settings/fwupdate.h"
#include "src/gui/shell/gui.h"
#include "src/system/core/config.h"
#include "src/system/device/led.h"
#include "src/system/device/opmode.h"
#include "src/system/device/ota.h"
#include "src/system/device/power.h"
#include "src/system/net/wifi.h"

#define OTA_AUTO_INTERVAL_SECS (12L * 3600L) // twice a day
#define OTA_AUTO_RETRY_SECS 300L             // 5 min between failed retries
#define OTA_AUTO_BOOT_DELAY_MS 15000u
#define OTA_AUTO_CHECK_TIMER_MS (15u * 60u * 1000u)
#define OTA_AUTO_POLL_MS 1000u
#define VALID_EPOCH 1700000000L

static bool g_inited;
static bool g_enabled = true;
static bool g_check_in_flight;
static bool g_pending_valid;
static char g_pending_tag[32];
static char g_pending_name[128];
static long g_last_check_ts;
static long g_last_attempt_mono;

static pthread_mutex_t g_link_lock = PTHREAD_MUTEX_INITIALIZER;
static bool g_link_post_queued;

static lv_timer_t *g_boot_timer;
static lv_timer_t *g_periodic_timer;
static lv_timer_t *g_poll_timer;

static long mono_secs(void) {
	struct timespec ts;
	if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
		return 0;
	}
	return (long)ts.tv_sec;
}

static bool wifi_connected_now(void) {
#ifdef HOST_BUILD
	return false;
#else
	if (!wifi_get_enabled()) {
		return false;
	}
	wifi_status_t st;
	wifi_get_status(&st);
	return st.state == WIFI_STATE_CONNECTED && st.ip[0] != '\0';
#endif
}

static bool check_due(void) {
	long now_mono = mono_secs();
	if (g_last_attempt_mono > 0 && now_mono - g_last_attempt_mono < OTA_AUTO_RETRY_SECS) {
		return false;
	}
	long now_epoch = (long)time(NULL);
	if (now_epoch >= VALID_EPOCH && g_last_check_ts >= VALID_EPOCH) {
		return (now_epoch - g_last_check_ts) >= OTA_AUTO_INTERVAL_SECS;
	}
	if (g_last_check_ts > 0 && now_mono > 0 && g_last_attempt_mono > 0) {
		return (now_mono - g_last_attempt_mono) >= OTA_AUTO_INTERVAL_SECS;
	}
	return true;
}

static void maybe_start_check(void) {
	if (!g_inited || !g_enabled || g_check_in_flight || ota_busy()) {
		return;
	}
	if (!opmode_allows_wifi() || !wifi_connected_now()) {
		return;
	}
	if (!check_due()) {
		return;
	}
	g_last_attempt_mono = mono_secs();
	if (ota_check_start()) {
		g_check_in_flight = true;
		if (g_poll_timer) {
			lv_timer_resume(g_poll_timer);
		}
	}
}

static void poll_timer_cb(lv_timer_t *t) {
	(void)t;
	if (!g_check_in_flight) {
		if (g_poll_timer) lv_timer_pause(g_poll_timer);
		return;
	}
	ota_state_t st = ota_state();
	if (st == OTA_CHECKING) {
		return;
	}
	if (g_poll_timer) {
		lv_timer_pause(g_poll_timer);
	}
	g_check_in_flight = false;
	if (st != OTA_FINISHED) {
		return;
	}
	ota_result_t r = ota_result();
	if (r == OTA_OK || r == OTA_UP_TO_DATE) {
		long now_epoch = (long)time(NULL);
		if (now_epoch >= VALID_EPOCH) {
			g_last_check_ts = now_epoch;
			config_set_int("system", "ota_last_check_ts", now_epoch);
			config_save();
		}
	}
	if (r == OTA_OK) {
		const ota_release_t *rel = ota_release();
		const char *dismissed = config_get("system", "ota_dismissed_tag", "");
		const char *taken = config_get("system", "ota_taken_tag", "");
		if (rel && rel->tag[0] &&
			strcmp(rel->tag, dismissed ? dismissed : "") != 0 &&
			strcmp(rel->tag, taken ? taken : "") != 0) {
			snprintf(g_pending_tag, sizeof(g_pending_tag), "%s", rel->tag);
			snprintf(g_pending_name, sizeof(g_pending_name), "%s", rel->name[0] ? rel->name : rel->tag);
			g_pending_valid = true;
			led_notify_update_ready();
			printf("ota_auto: update available %s\n", g_pending_tag);
		}
	}
	ota_acknowledge();
}

static void boot_timer_cb(lv_timer_t *t) {
	(void)t;
	if (g_boot_timer) {
		lv_timer_delete(g_boot_timer);
		g_boot_timer = NULL;
	}
	maybe_start_check();
}

static void periodic_timer_cb(lv_timer_t *t) {
	(void)t;
	maybe_start_check();
}

static void link_online_ui(void *unused) {
	(void)unused;
	pthread_mutex_lock(&g_link_lock);
	g_link_post_queued = false;
	pthread_mutex_unlock(&g_link_lock);
	maybe_start_check();
}

void ota_auto_init(void) {
	if (g_inited) {
		return;
	}
	g_inited = true;
	g_enabled = config_get_bool("system", "auto_update_notices", true);
	g_last_check_ts = config_get_int("system", "ota_last_check_ts", 0);

	g_poll_timer = lv_timer_create(poll_timer_cb, OTA_AUTO_POLL_MS, NULL);
	if (g_poll_timer) {
		lv_timer_pause(g_poll_timer);
	}
	g_boot_timer = lv_timer_create(boot_timer_cb, OTA_AUTO_BOOT_DELAY_MS, NULL);
	g_periodic_timer = lv_timer_create(periodic_timer_cb, OTA_AUTO_CHECK_TIMER_MS, NULL);
	if (g_periodic_timer) {
		power_pause_in_standby(g_periodic_timer);
	}
}

void ota_auto_link_online(void) {
	if (!g_inited) {
		return;
	}
	pthread_mutex_lock(&g_link_lock);
	if (g_link_post_queued) {
		pthread_mutex_unlock(&g_link_lock);
		return;
	}
	g_link_post_queued = true;
	pthread_mutex_unlock(&g_link_lock);
	if (!gui_post(link_online_ui, NULL)) {
		pthread_mutex_lock(&g_link_lock);
		g_link_post_queued = false;
		pthread_mutex_unlock(&g_link_lock);
	}
}

void ota_auto_release_taken(void) {
	const ota_release_t *rel = ota_release();
	const char *tag = (rel && rel->tag[0]) ? rel->tag : g_pending_tag;
	if (tag && tag[0]) {
		config_set("system", "ota_taken_tag", tag);
		config_set("system", "ota_dismissed_tag", "");
		config_save();
	}
	g_pending_valid = false;
	g_pending_tag[0] = '\0';
	g_pending_name[0] = '\0';
}

bool ota_auto_enabled(void) {
	return g_enabled;
}

void ota_auto_set_enabled(bool on) {
	g_enabled = on;
	config_set_bool("system", "auto_update_notices", on);
	config_save();
	if (!on) {
		g_pending_valid = false;
	} else {
		g_last_attempt_mono = 0;
		maybe_start_check();
	}
}

bool ota_auto_has_pending(char *tag_out, size_t tag_sz, char *name_out, size_t name_sz) {
	if (!g_enabled || !g_pending_valid || !g_pending_tag[0]) {
		return false;
	}
	if (tag_out && tag_sz) {
		snprintf(tag_out, tag_sz, "%s", g_pending_tag);
	}
	if (name_out && name_sz) {
		snprintf(name_out, name_sz, "%s", g_pending_name[0] ? g_pending_name : g_pending_tag);
	}
	return true;
}

void ota_auto_dismiss_pending(void) {
	if (g_pending_tag[0]) {
		config_set("system", "ota_dismissed_tag", g_pending_tag);
		config_save();
	}
	g_pending_valid = false;
}

void ota_auto_open_pending(void) {
	fwupdate_show_release();
}

#endif /* __EMSCRIPTEN__ */
