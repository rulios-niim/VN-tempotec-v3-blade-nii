#include "opmode.h"

#include <stdio.h>
#include <stdlib.h>

#include "src/system/addons/extplugins.h"
#include "src/system/audio/audio.h"
#include "src/system/audio/usbdac.h"
#include "src/system/bluetooth/bluetooth.h"
#include "src/system/bluetooth/btreceiver.h"
#include "src/system/core/config.h"
#include "src/system/device/led.h"
#include "src/system/device/power.h"
#include "src/system/net/wifi.h"
#include "src/system/net/wifitransfer.h"
#include "src/system/playback/device_state.h"
#include "src/system/playback/sleeptimer.h"
#include "src/system/remote/airplay.h"
#include "src/system/remote/dlna.h"
#include "src/system/remote/sonixlink.h"
#include "src/system/streaming/ytmusic.h"

static opmode_t g_mode = OPMODE_NORMAL;
static opmode_ui_cb_t g_ui_cb;
static bool g_initialized;

static opmode_t clamp_mode(int v) {
	if (v < 0 || v >= OPMODE_COUNT) {
		return OPMODE_NORMAL;
	}
	return (opmode_t)v;
}

const char *opmode_name_key(opmode_t mode) {
	switch (mode) {
		case OPMODE_OFFLINE: return "opmode_offline";
		case OPMODE_DAC_ONLY: return "opmode_dac";
		case OPMODE_POWER_SAVER: return "opmode_powersaver";
		case OPMODE_FOCUS: return "opmode_focus";
		case OPMODE_STREAMING_SLEEP: return "opmode_stream_sleep";
		case OPMODE_NORMAL:
		default: return "opmode_normal";
	}
}

const char *opmode_desc_key(opmode_t mode) {
	switch (mode) {
		case OPMODE_OFFLINE: return "opmode_offline_desc";
		case OPMODE_DAC_ONLY: return "opmode_dac_desc";
		case OPMODE_POWER_SAVER: return "opmode_powersaver_desc";
		case OPMODE_FOCUS: return "opmode_focus_desc";
		case OPMODE_STREAMING_SLEEP: return "opmode_stream_sleep_desc";
		case OPMODE_NORMAL:
		default: return "opmode_normal_desc";
	}
}

opmode_t opmode_get(void) {
	if (!g_initialized) {
		g_mode = clamp_mode((int)config_get_int("system", "operating_mode", OPMODE_NORMAL));
		g_initialized = true;
	}
	return g_mode;
}

void opmode_set_ui_callback(opmode_ui_cb_t cb) {
	g_ui_cb = cb;
}

bool opmode_allows_wifi(void) {
	opmode_t m = opmode_get();
	return m == OPMODE_NORMAL || m == OPMODE_STREAMING_SLEEP;
}
bool opmode_allows_bluetooth(void) {
	opmode_t m = opmode_get();
	return m == OPMODE_NORMAL || m == OPMODE_OFFLINE || m == OPMODE_FOCUS || m == OPMODE_STREAMING_SLEEP;
}
bool opmode_allows_net_daemons(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_allows_streaming(void) {
	opmode_t m = opmode_get();
	return m == OPMODE_NORMAL || m == OPMODE_STREAMING_SLEEP;
}
bool opmode_allows_audiobooks(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_allows_more(void) {
	opmode_t m = opmode_get();
	return m == OPMODE_NORMAL || m == OPMODE_FOCUS;
}
bool opmode_allows_games(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_allows_extplugins(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_is_dac_locked(void) { return opmode_get() == OPMODE_DAC_ONLY; }
bool opmode_is_focus(void) { return opmode_get() == OPMODE_FOCUS; }
bool opmode_is_minimal_ui(void) { return opmode_get() == OPMODE_POWER_SAVER; }
bool opmode_is_streaming_sleep(void) { return opmode_get() == OPMODE_STREAMING_SLEEP; }

int opmode_sleep_minutes(void) {
	int m = (int)config_get_int("opmode", "sleep_minutes", 30);
	if (m < 0) m = 0;
	if (m > 240) m = 240;
	return m;
}

static void apply_auto_sleep_timer(void) {
	int mins = opmode_sleep_minutes();
	if (mins > 0) {
		sleeptimer_set_minutes(SLEEPTIMER_MUSIC, mins);
		sleeptimer_set_enabled(SLEEPTIMER_MUSIC, true);
		sleeptimer_set_minutes(SLEEPTIMER_PODCAST, mins);
		sleeptimer_set_enabled(SLEEPTIMER_PODCAST, true);
	} else {
		sleeptimer_set_enabled(SLEEPTIMER_MUSIC, false);
		sleeptimer_set_enabled(SLEEPTIMER_PODCAST, false);
	}
}

void opmode_set_sleep_minutes(int minutes) {
	if (minutes < 0) minutes = 0;
	if (minutes > 240) minutes = 240;
	config_set_int("opmode", "sleep_minutes", minutes);
	config_save();
	opmode_t cur = opmode_get();
	if (cur == OPMODE_STREAMING_SLEEP || cur == OPMODE_FOCUS) {
		apply_auto_sleep_timer();
	}
}

static void snapshot_normal_settings(void) {
	if (config_get_int("opmode_saved", "has_snapshot", 0) != 0) {
		return; // preserve the original Normal snapshot across special-mode hops
	}
	config_set_int("opmode_saved", "has_snapshot", 1);
	config_set_int("opmode_saved", "wifi", wifi_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "bt", bluetooth_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "sonixlink", sonixlink_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "niihub", niihub_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "dlna", dlna_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "airplay", airplay_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "yt_keepalive", ytmusic_keepalive_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "double_tap_wake", power_double_tap_wake_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "player_layout", (int)config_get_int("screen", "player_layout_alt", 0));
	config_set_int("opmode_saved", "led_enabled", config_get_bool("power", "led_on", true) ? 1 : 0);
	config_set_int("opmode_saved", "led_visualizer", config_get_bool("power", "led_visualizer", false) ? 1 : 0);
	config_set_int("opmode_saved", "screen_off_seconds", (int)config_get_int("power", "screen_off_seconds", 30));
	config_set_int("opmode_saved", "brightness", (int)config_get_int("screen", "brightness", -1));
	config_set_int("opmode_saved", "fade_enabled", config_get_bool("audio", "fade", false) ? 1 : 0);
	config_set_int("opmode_saved", "fade_seconds", (int)config_get_int("audio", "fade_seconds", 3));
	config_set_int("opmode_saved", "standby_mem", config_get_bool("power", "standby_mem", true) ? 1 : 0);
	config_set_int("opmode_saved", "auto_off", config_get_bool("power", "auto_off", false) ? 1 : 0);
	config_set_int("opmode_saved", "auto_off_minutes", (int)config_get_int("power", "auto_off_minutes", 30));
	config_set_int("opmode_saved", "sleep_music_en", sleeptimer_enabled(SLEEPTIMER_MUSIC) ? 1 : 0);
	config_set_int("opmode_saved", "sleep_music_min", sleeptimer_minutes(SLEEPTIMER_MUSIC));
	config_set_int("opmode_saved", "sleep_pod_en", sleeptimer_enabled(SLEEPTIMER_PODCAST) ? 1 : 0);
	config_set_int("opmode_saved", "sleep_pod_min", sleeptimer_minutes(SLEEPTIMER_PODCAST));
	config_set_int("opmode_saved", "sleep_book_en", sleeptimer_enabled(SLEEPTIMER_AUDIOBOOK) ? 1 : 0);
	config_set_int("opmode_saved", "sleep_book_min", sleeptimer_minutes(SLEEPTIMER_AUDIOBOOK));
	config_save();
}

static int apply_normal_baseline_from_snapshot(bool is_boot, bool clear_snapshot) {
	int saved_layout = -1;
	if (usbdac_is_active()) {
		usbdac_stop();
	}
	if (config_get_int("opmode_saved", "has_snapshot", 0) == 0) {
		return saved_layout;
	}
	bool want_wifi = config_get_int("opmode_saved", "wifi", 0) != 0;
	bool want_bt = config_get_int("opmode_saved", "bt", 0) != 0;
	bool want_link = config_get_int("opmode_saved", "sonixlink", 0) != 0;
	bool want_nii = config_get_int("opmode_saved", "niihub", 0) != 0;
	bool want_dlna = config_get_int("opmode_saved", "dlna", 0) != 0;
	bool want_airplay = config_get_int("opmode_saved", "airplay", 0) != 0;
	bool want_keepalive = config_get_int("opmode_saved", "yt_keepalive", 0) != 0;
	bool want_dtap = config_get_int("opmode_saved", "double_tap_wake", 1) != 0;
	bool want_led = config_get_int("opmode_saved", "led_enabled", 1) != 0;
	bool want_led_viz = config_get_int("opmode_saved", "led_visualizer", 0) != 0;
	int screen_off_s = (int)config_get_int("opmode_saved", "screen_off_seconds", 30);
	long saved_bright = config_get_int("opmode_saved", "brightness", -1);
	bool want_fade = config_get_int("opmode_saved", "fade_enabled", 0) != 0;
	int fade_secs = (int)config_get_int("opmode_saved", "fade_seconds", 3);
	bool want_standby = config_get_int("opmode_saved", "standby_mem", 1) != 0;
	bool want_auto_off = config_get_int("opmode_saved", "auto_off", 0) != 0;
	int auto_off_mins = (int)config_get_int("opmode_saved", "auto_off_minutes", 30);
	saved_layout = (int)config_get_int("opmode_saved", "player_layout", 0);

	config_set_bool("power", "led_on", want_led);
	led_set_enabled(want_led);
	config_set_bool("power", "led_visualizer", want_led_viz);
	led_set_visualizer(want_led_viz);
	power_set_double_tap_wake(want_dtap);

	config_set_int("power", "screen_off_seconds", screen_off_s);
	power_set_screen_off_timeout((uint32_t)(screen_off_s > 0 ? screen_off_s : 0) * 1000U);
	power_set_screen_off_enabled(screen_off_s > 0);

	power_set_standby_enabled(want_standby);
	power_set_auto_off(want_auto_off, (uint32_t)(auto_off_mins > 0 ? auto_off_mins : 30));
	audio_set_fade(want_fade, fade_secs);

	if (saved_bright >= 0) {
		config_set_int("screen", "brightness", (int)saved_bright);
		power_set_brightness(saved_bright);
	}

	sleeptimer_set_minutes(SLEEPTIMER_MUSIC, (int)config_get_int("opmode_saved", "sleep_music_min", 0));
	sleeptimer_set_enabled(SLEEPTIMER_MUSIC, config_get_int("opmode_saved", "sleep_music_en", 0) != 0);
	sleeptimer_set_minutes(SLEEPTIMER_PODCAST, (int)config_get_int("opmode_saved", "sleep_pod_min", 0));
	sleeptimer_set_enabled(SLEEPTIMER_PODCAST, config_get_int("opmode_saved", "sleep_pod_en", 0) != 0);
	sleeptimer_set_minutes(SLEEPTIMER_AUDIOBOOK, (int)config_get_int("opmode_saved", "sleep_book_min", 0));
	sleeptimer_set_enabled(SLEEPTIMER_AUDIOBOOK, config_get_int("opmode_saved", "sleep_book_en", 0) != 0);

	if (!is_boot) {
		if (want_wifi && opmode_allows_wifi() && !wifi_get_enabled()) {
			wifi_set_enabled(true);
		}
		if (want_bt && opmode_allows_bluetooth() && !bluetooth_get_enabled()) {
			bluetooth_set_enabled(true);
		}
		if (clear_snapshot) {
			sonixlink_set_enabled(want_link);
			niihub_set_enabled(want_nii);
			dlna_set_enabled(want_dlna);
			airplay_set_enabled(want_airplay);
			ytmusic_keepalive_set_enabled(want_keepalive);
			if (opmode_allows_extplugins()) {
				extplugins_rescan();
			}
		}
	}

	if (clear_snapshot) {
		config_set_int("screen", "player_layout_alt", saved_layout);
		config_set_int("opmode_saved", "has_snapshot", 0);
	}
	config_save();
	return saved_layout;
}

static void disable_network_daemons_only(void) {
	if (wifitransfer_running()) {
		wifitransfer_release_card();
	}
	if (niihub_get_enabled()) {
		niihub_set_enabled(false);
	}
	if (sonixlink_get_enabled()) {
		sonixlink_set_enabled(false);
	}
	if (dlna_get_enabled()) {
		dlna_set_enabled(false);
	}
	if (airplay_get_enabled()) {
		airplay_set_enabled(false);
	}
	if (ytmusic_keepalive_is_running()) {
		ytmusic_keepalive_shutdown();
	}
}

static void disable_wifi_services(void) {
	disable_network_daemons_only();
	if (wifi_get_enabled()) {
		wifi_set_enabled(false);
	}
}

static void apply_dim_brightness_pct(int pct) {
	long max_b = power_get_max_brightness();
	long min_b = power_get_min_brightness();
	if (max_b > 0 && pct > 0) {
		long target = (max_b * pct) / 100;
		if (target < min_b) target = min_b;
		if (power_get_brightness() > target) {
			power_set_brightness(target);
		}
	}
}

static void ensure_idle_auto_off(uint32_t default_minutes) {
	if (!config_get_bool("power", "auto_off", false)) {
		power_set_auto_off(true, default_minutes);
	}
}

static void apply_mode_system(opmode_t mode, bool is_boot) {
	switch (mode) {
		case OPMODE_OFFLINE:
			disable_wifi_services();
			extplugins_shutdown();
			config_set_bool("power", "led_visualizer", false);
			led_set_visualizer(false);
			power_set_standby_enabled(true);
			if (config_get_int("power", "screen_off_seconds", 0) <= 0) {
				power_set_screen_off_timeout(30000U);
				power_set_screen_off_enabled(true);
			}
			// Bluetooth intentionally remains allowed so users can pair
			// wireless headphones while completely offline.
			if (!is_boot) {
				config_set_int("screen", "player_layout_alt", 0); // one-time switch to lightweight Standard
				config_save();
			}
			break;

		case OPMODE_DAC_ONLY:
			disable_wifi_services();
			if (btreceiver_is_active()) {
				btreceiver_stop();
			}
			if (bluetooth_get_enabled()) {
				bluetooth_set_enabled(false);
			}
			extplugins_shutdown();
			config_set_bool("power", "led_visualizer", false);
			led_set_visualizer(false);
			// Keep status LED on so PCM/DSD sample-rate indicator remains visible.
			power_set_double_tap_wake(false);
			power_set_screen_off_timeout(30000U);
			power_set_screen_off_enabled(true);
			apply_dim_brightness_pct(40);
			device_state_stop();
			usbdac_start();
			break;

		case OPMODE_POWER_SAVER:
			disable_wifi_services();
			if (btreceiver_is_active()) {
				btreceiver_stop();
			}
			if (bluetooth_get_enabled()) {
				bluetooth_set_enabled(false);
			}
			extplugins_shutdown();
			config_set_bool("power", "led_on", false);
			led_set_enabled(false);
			config_set_bool("power", "led_visualizer", false);
			led_set_visualizer(false);
			// Let the Goodix touch IC fully power down during sleep.
			power_set_double_tap_wake(false);
			power_set_screen_off_timeout(15000U);
			power_set_screen_off_enabled(true);
			apply_dim_brightness_pct(20);
			audio_set_fade(false, 0);
			power_set_standby_enabled(true);
			ensure_idle_auto_off(15);
			if (!is_boot) {
				config_set_int("screen", "player_layout_alt", 0); // one-time switch to lightweight Standard
				config_save();
			}
			break;

		case OPMODE_FOCUS:
			disable_wifi_services();
			extplugins_shutdown();
			config_set_bool("power", "led_on", false);
			led_set_enabled(false);
			config_set_bool("power", "led_visualizer", false);
			led_set_visualizer(false);
			power_set_double_tap_wake(false);
			power_set_screen_off_timeout(20000U);
			power_set_screen_off_enabled(true);
			apply_dim_brightness_pct(25);
			power_set_standby_enabled(true);
			ensure_idle_auto_off(15);
			apply_auto_sleep_timer();
			if (!is_boot) {
				config_set_int("screen", "player_layout_alt", 0); // one-time switch to lightweight Standard
				config_save();
			}
			// Bluetooth stays allowed for quiet/wireless listening.
			break;

		case OPMODE_STREAMING_SLEEP:
			// Keep Wi-Fi, Bluetooth and Streaming active for bedtime YouTube/Podcasts/Tidal,
			// while shutting down server daemons, SD plugins, LED, crossfade, and dimming the display.
			disable_network_daemons_only();
			extplugins_shutdown();
			config_set_bool("power", "led_on", false);
			led_set_enabled(false);
			config_set_bool("power", "led_visualizer", false);
			led_set_visualizer(false);
			power_set_double_tap_wake(false);
			power_set_screen_off_timeout(20000U);
			power_set_screen_off_enabled(true);
			apply_dim_brightness_pct(25);
			audio_set_fade(false, 0);
			power_set_standby_enabled(true);
			ensure_idle_auto_off(15);
			apply_auto_sleep_timer();
			if (!is_boot) {
				config_set_int("screen", "player_layout_alt", 0); // one-time switch to lightweight Standard
				config_save();
			}
			break;

		case OPMODE_NORMAL:
		default:
			break;
	}
}

void opmode_init(void) {
	g_mode = clamp_mode((int)config_get_int("system", "operating_mode", OPMODE_NORMAL));
	g_initialized = true;
	if (g_mode != OPMODE_NORMAL) {
		fprintf(stderr, "opmode: booting in special mode %d (%s)\n", (int)g_mode, opmode_name_key(g_mode));
		apply_mode_system(g_mode, true);
	}
}

bool opmode_set(opmode_t mode) {
	mode = clamp_mode((int)mode);
	opmode_t prev = opmode_get();
	if (prev == mode) {
		return true;
	}

	int saved_layout = -1;
	if (prev == OPMODE_NORMAL && mode != OPMODE_NORMAL) {
		snapshot_normal_settings();
	}

	g_mode = mode;
	config_set_int("system", "operating_mode", (int)mode);
	config_save();

	fprintf(stderr, "opmode: %d -> %d (%s)\n", (int)prev, (int)mode, opmode_name_key(mode));

	if (mode == OPMODE_NORMAL) {
		saved_layout = apply_normal_baseline_from_snapshot(false, true);
	} else {
		if (prev != OPMODE_NORMAL) {
			(void)apply_normal_baseline_from_snapshot(false, false);
		}
		apply_mode_system(mode, false);
	}

	if (g_ui_cb) {
		g_ui_cb(prev, mode, false, saved_layout);
	}
	return true;
}
