#include "gestures.h"

#include "src/system/core/config.h"

// Read once and kept, like coverflow_enabled(): the answer is asked for on
// every press that lands on the status bar or the bottom edge of the screen, and
// going back to the config file for it -- a set of strings compared by name --
// is work a touch handler has no business doing.
static bool loaded;
static bool stock;

static bool swipe_up_home_loaded;
static bool swipe_up_home;

static bool right_edge_player_loaded;
static bool right_edge_player;

bool gestures_stock(void) {
	if (!loaded) {
		loaded = true;
		stock = config_get_bool("ui", "stock_gestures", true);
	}
	return stock;
}

void gestures_set_stock(bool on) {
	loaded = true;
	stock = on;
	config_set_bool("ui", "stock_gestures", on);
	config_save();
}

gesture_top_action_t gestures_top_action(void) {
	// Read directly from config (O(1) lookup) so changes made from the
	// SonixLink Web UI take effect immediately without requiring a reboot.
	int v = (int)config_get_int("ui", "top_swipe_action", GESTURE_TOP_EQ);
	if (v < 0 || v >= GESTURE_TOP_COUNT) v = GESTURE_TOP_EQ;
	return (gesture_top_action_t)v;
}

void gestures_set_top_action(gesture_top_action_t act) {
	int v = (int)act;
	if (v < 0 || v >= GESTURE_TOP_COUNT) v = GESTURE_TOP_EQ;
	config_set_int("ui", "top_swipe_action", v);
	config_save();
}

bool gestures_swipe_up_home(void) {
	if (!swipe_up_home_loaded) {
		swipe_up_home_loaded = true;
		swipe_up_home = config_get_bool("ui", "swipe_up_home", true);
	}
	return swipe_up_home;
}

void gestures_set_swipe_up_home(bool on) {
	swipe_up_home_loaded = true;
	swipe_up_home = on;
	config_set_bool("ui", "swipe_up_home", on);
	config_save();
}

bool gestures_right_edge_player(void) {
	if (!right_edge_player_loaded) {
		right_edge_player_loaded = true;
		right_edge_player = config_get_bool("ui", "right_edge_player", true);
	}
	return right_edge_player;
}

void gestures_set_right_edge_player(bool on) {
	right_edge_player_loaded = true;
	right_edge_player = on;
	config_set_bool("ui", "right_edge_player", on);
	config_save();
}
