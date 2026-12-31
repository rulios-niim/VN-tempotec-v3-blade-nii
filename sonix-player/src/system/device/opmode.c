#include "opmode.h"

#include <stdio.h>
#include <stdlib.h>

#include "src/system/addons/extplugins.h"
#include "src/system/audio/usbdac.h"
#include "src/system/bluetooth/bluetooth.h"
#include "src/system/core/config.h"
#include "src/system/device/led.h"
#include "src/system/device/power.h"
#include "src/system/net/wifi.h"
#include "src/system/net/wifitransfer.h"
#include "src/system/playback/device_state.h"
#include "src/system/remote/airplay.h"
#include "src/system/remote/dlna.h"
#include "src/system/remote/sonixlink.h"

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

bool opmode_allows_wifi(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_allows_bluetooth(void) {
	opmode_t m = opmode_get();
	return m == OPMODE_NORMAL || m == OPMODE_OFFLINE || m == OPMODE_FOCUS;
}
bool opmode_allows_streaming(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_allows_audiobooks(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_allows_more(void) {
	opmode_t m = opmode_get();
	return m == OPMODE_NORMAL || m == OPMODE_FOCUS;
}
bool opmode_allows_games(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_allows_extplugins(void) { return opmode_get() == OPMODE_NORMAL; }
bool opmode_is_dac_locked(void) { return opmode_get() == OPMODE_DAC_ONLY; }
bool opmode_is_focus(void) { return opmode_get() == OPMODE_FOCUS; }

static void snapshot_normal_settings(void) {
	if (config_get_int("opmode_saved", "has_snapshot", 0) != 0) {
		return; // preserve the original Normal snapshot across special-mode hops
	}
	config_set_int("opmode_saved", "has_snapshot", 1);
	config_set_int("opmode_saved", "wifi", wifi_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "bt", bluetooth_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "sonixlink", sonixlink_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "dlna", dlna_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "airplay", airplay_get_enabled() ? 1 : 0);
	config_set_int("opmode_saved", "player_layout", (int)config_get_int("screen", "player_layout_alt", 0));
	config_set_int("opmode_saved", "led_enabled", config_get_bool("power", "led_on", true) ? 1 : 0);
	config_set_int("opmode_saved", "screen_off_seconds", (int)config_get_int("power", "screen_off_seconds", 30));
	config_set_int("opmode_saved", "brightness", (int)config_get_int("screen", "brightness", -1));
	config_save();
}

static int restore_normal_settings(bool is_boot) {
	int saved_layout = -1;
	if (config_get_int("opmode_saved", "has_snapshot", 0) == 0) {
		return saved_layout;
	}
	bool want_wifi = config_get_int("opmode_saved", "wifi", 0) != 0;
	bool want_bt = config_get_int("opmode_saved", "bt", 0) != 0;
	bool want_link = config_get_int("opmode_saved", "sonixlink", 0) != 0;
	bool want_dlna = config_get_int("opmode_saved", "dlna", 0) != 0;
	bool want_airplay = config_get_int("opmode_saved", "airplay", 0) != 0;
	bool want_led = config_get_int("opmode_saved", "led_enabled", 1) != 0;
	int screen_off_s = (int)config_get_int("opmode_saved", "screen_off_seconds", 30);
	long saved_bright = config_get_int("opmode_saved", "brightness", -1);
	saved_layout = (int)config_get_int("opmode_saved", "player_layout", 0);

	if (usbdac_is_active()) {
		usbdac_stop();
	}
	config_set_bool("power", "led_on", want_led);
	led_set_enabled(want_led);

	config_set_int("power", "screen_off_seconds", screen_off_s);
	power_set_screen_off_timeout((uint32_t)(screen_off_s > 0 ? screen_off_s : 0) * 1000U);
	power_set_screen_off_enabled(screen_off_s > 0);

	if (saved_bright >= 0) {
		config_set_int("screen", "brightness", (int)saved_bright);
		power_set_brightness(saved_bright);
	}

	if (!is_boot) {
		if (want_wifi && !wifi_get_enabled()) {
			wifi_set_enabled(true);
		}
		if (want_bt && !bluetooth_get_enabled()) {
			bluetooth_set_enabled(true);
		}
		sonixlink_set_enabled(want_link);
		dlna_set_enabled(want_dlna);
		airplay_set_enabled(want_airplay);
	}

	config_set_int("screen", "player_layout_alt", saved_layout);
	config_set_int("opmode_saved", "has_snapshot", 0);
	config_save();
	return saved_layout;
}

static void disable_wifi_services(void) {
	if (wifitransfer_running()) {
		wifitransfer_release_card();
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
	if (wifi_get_enabled()) {
		wifi_set_enabled(false);
	}
}

static void apply_mode_system(opmode_t mode, bool is_boot) {
	switch (mode) {
		case OPMODE_OFFLINE:
			disable_wifi_services();
			extplugins_shutdown();
			// Bluetooth intentionally remains allowed and untouched so users
			// can pair wireless headphones while completely offline.
			if (!is_boot) {
				config_set_int("screen", "player_layout_alt", 0); // one-time switch to lightweight Standard
				config_save();
			}
			break;

		case OPMODE_DAC_ONLY:
			disable_wifi_services();
			if (bluetooth_get_enabled()) {
				bluetooth_set_enabled(false);
			}
			extplugins_shutdown();
			device_state_stop();
			usbdac_start();
			break;

		case OPMODE_POWER_SAVER:
			disable_wifi_services();
			if (bluetooth_get_enabled()) {
				bluetooth_set_enabled(false);
			}
			extplugins_shutdown();
			config_set_bool("power", "led_on", false);
			led_set_enabled(false);
			power_set_screen_off_timeout(15000U);
			power_set_screen_off_enabled(true);
			{
				long max_b = power_get_max_brightness();
				long min_b = power_get_min_brightness();
				if (max_b > 0) {
					long target = max_b / 4;
					if (target < min_b) target = min_b;
					if (power_get_brightness() > target) {
						power_set_brightness(target);
					}
				}
			}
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
			// Bluetooth stays allowed for quiet/wireless listening.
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
		saved_layout = restore_normal_settings(false);
	} else {
		if (prev == OPMODE_DAC_ONLY && mode != OPMODE_DAC_ONLY && usbdac_is_active()) {
			usbdac_stop();
		}
		apply_mode_system(mode, false);
	}

	if (g_ui_cb) {
		g_ui_cb(prev, mode, false, saved_layout);
	}
	return true;
}
