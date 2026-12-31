#ifndef SONIX_PLUGIN_API_H
#define SONIX_PLUGIN_API_H

/*
 * V3 Blade Nii - External microSD Plugin C ABI (v1)
 *
 * Pure C header (zero LVGL dependency). Every external plugin compiled as a
 * shared library (.so) and placed in <SD>/Plugins/<id>/ exports one symbol:
 *
 *   const sonix_plugin_info_t *sonix_plugin_register(void);
 *
 * Firmware binaries are linked with -Wl,--export-dynamic, so plugins that
 * include LVGL 9.6.0 headers may also create widgets inside host->screen_create().
 * Plugins that only use this struct remain binary-compatible across minor updates.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SONIX_PLUGIN_ABI_VERSION 1u
#define SONIX_PLUGIN_ENTRY_SYMBOL "sonix_plugin_register"

typedef struct {
	bool playing;
	bool paused;
	int volume;        /* 0..100 */
	int position_ms;
	int duration_ms;
	char title[128];
	char artist[128];
	char album[128];
	char path[256];
} sonix_plugin_audio_info_t;

typedef struct {
	uint32_t abi_version;
	const char *firmware_version;
	int screen_width;
	int screen_height;

	/* Storage & logging */
	const char *(*sd_root)(void);
	void (*log)(const char *tag, const char *fmt, ...);

	/* Persistent configuration (device_config.ini) */
	const char *(*config_get)(const char *section, const char *key, const char *fallback);
	void (*config_set)(const char *section, const char *key, const char *value);
	void (*config_save)(void);

	/* Localization & notifications */
	const char *(*tr)(const char *key);
	void (*toast_info)(const char *msg);
	void (*toast_error)(const char *msg);

	/* Audio control & playback snapshot */
	bool (*audio_get_info)(sonix_plugin_audio_info_t *out);
	void (*audio_play_pause)(void);
	void (*audio_next)(void);
	void (*audio_prev)(void);
	void (*audio_set_volume)(int vol);
	bool (*audio_play_file)(const char *path);

	/* Screen management (void * represents lv_obj_t * on the GUI thread) */
	void *(*screen_create)(void);
	void (*screen_switch)(void *screen);
	void (*screen_back)(void);

	/* Post a callback onto the LVGL GUI thread (safe from worker threads) */
	bool (*gui_post)(void (*fn)(void *), void *user);

	/* Optional Home Screen clock subline hook (pass "" to clear; rgb_hex==0 uses default) */
	void (*homescreen_set_subline)(const char *plugin_id, const char *text, uint32_t rgb_hex);

	/* Launch firmware's native full-screen image viewer (JPEG/PNG) for an SD file */
	bool (*picture_open_file)(const char *path);
} sonix_plugin_host_t;

typedef struct {
	uint32_t abi_version;
	const char *id;
	const char *name;
	const char *version;
	const char *author;
	const char *description;

	/* Called once after dlopen(); return false to refuse loading. */
	bool (*on_init)(const sonix_plugin_host_t *host);
	/* Called when the user taps Open in the SD Plugins manager (optional). */
	void (*on_open)(void);
	/* Called before dlclose() or shutdown (optional). */
	void (*on_deinit)(void);
} sonix_plugin_info_t;

typedef const sonix_plugin_info_t *(*sonix_plugin_register_fn)(void);

#ifdef __cplusplus
}
#endif

#endif /* SONIX_PLUGIN_API_H */
