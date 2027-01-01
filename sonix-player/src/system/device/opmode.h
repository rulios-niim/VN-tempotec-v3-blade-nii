#ifndef OPMODE_H
#define OPMODE_H

#include <stdbool.h>

// Special operating modes ("Che do dac thu").
// Pure system module (zero LVGL includes).
//
// Persisted under [system] operating_mode = 0..4.
// Switching away from OPMODE_NORMAL snapshots the user's Normal settings under
// [opmode_saved] (once; hopping between special modes never overwrites it).
// Returning to OPMODE_NORMAL restores that snapshot cleanly.

typedef enum {
	OPMODE_NORMAL = 0,
	OPMODE_OFFLINE = 1,
	OPMODE_DAC_ONLY = 2,
	OPMODE_POWER_SAVER = 3,
	OPMODE_FOCUS = 4,
	OPMODE_STREAMING_SLEEP = 5,
	OPMODE_COUNT = 6,
} opmode_t;

typedef void (*opmode_ui_cb_t)(opmode_t prev, opmode_t next, bool is_boot, int saved_player_layout);

// Initializes the module from persisted config and enforces system rules at boot.
void opmode_init(void);

// Returns the currently active operating mode.
opmode_t opmode_get(void);

// Switches operating mode, saving/restoring Normal settings, applying system-level
// radio/service/LED/power/USB-DAC changes, and notifying the GUI callback.
bool opmode_set(opmode_t mode);

// Registers the GUI callback invoked after any mode change (from UI or WebUI).
void opmode_set_ui_callback(opmode_ui_cb_t cb);

// Translation keys for a mode's title and short description.
const char *opmode_name_key(opmode_t mode);
const char *opmode_desc_key(opmode_t mode);

// Policy query helpers used across system and GUI modules.
bool opmode_allows_wifi(void);
bool opmode_allows_bluetooth(void);
bool opmode_allows_net_daemons(void);
bool opmode_allows_streaming(void);
bool opmode_allows_audiobooks(void);
bool opmode_allows_more(void);
bool opmode_allows_games(void);
bool opmode_allows_extplugins(void);
bool opmode_is_dac_locked(void);
bool opmode_is_focus(void);
bool opmode_is_minimal_ui(void);
bool opmode_is_streaming_sleep(void);

// Configurable auto-stop timer duration (minutes) used by Streaming Sleep and Focus modes.
// 0 disables auto-arming the sleep timer when entering those modes.
int opmode_sleep_minutes(void);
void opmode_set_sleep_minutes(int minutes);

#endif /* OPMODE_H */
