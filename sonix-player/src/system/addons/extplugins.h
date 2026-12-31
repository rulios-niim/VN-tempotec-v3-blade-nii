#ifndef EXTPLUGINS_H
#define EXTPLUGINS_H

#include <stdbool.h>
#include "src/system/addons/sonix_plugin_api.h"

#define EXTPLUGINS_MAX 24

typedef enum {
	EXTPLUGIN_DISABLED = 0,
	EXTPLUGIN_READY,
	EXTPLUGIN_LOADED,
	EXTPLUGIN_ERROR,
	EXTPLUGIN_CRASHED,
	EXTPLUGIN_UNSUPPORTED,
} extplugin_state_t;

typedef struct {
	char id[48];
	char name[64];
	char version[24];
	char author[48];
	char description[160];
	char entry_file[64];
	char dir_path[320];
	char sha256[65];
	bool sha256_invalid;
	unsigned int min_abi;
	bool enabled;
	bool autostart;
	bool manifest_lazy;
	bool has_open;
	extplugin_state_t state;
	char error[128];
} extplugin_entry_t;

// Initializes the external microSD plugin manager and scans <sd_root>/Plugins/.
void extplugins_init(const sonix_plugin_host_t *host);

// Unloads all active plugins cleanly and rescans <sd_root>/Plugins/.
void extplugins_rescan(void);

// Returns how many external plugin manifests were discovered.
int extplugins_count(void);

// Returns the entry at index (0..extplugins_count()-1), or NULL if out of range.
const extplugin_entry_t *extplugins_at(int index);

// Persists [extplugins] enabled state and loads or readies/unloads the plugin.
bool extplugins_set_enabled(const char *id, bool enabled);

// Persists [extplugins_autostart] override (device priority; default false = lazy).
bool extplugins_set_autostart(const char *id, bool autostart);

// Unloads a running plugin back to EXTPLUGIN_READY (keeps it enabled).
bool extplugins_stop(const char *id);

// Invokes the plugin's on_open() callback (lazily loading it first if READY).
bool extplugins_open(const char *id);

// Cleanly calls on_deinit() and dlclose() on every loaded plugin.
void extplugins_shutdown(void);

#endif /* EXTPLUGINS_H */
