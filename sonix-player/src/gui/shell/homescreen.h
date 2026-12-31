#ifndef HOMESCREEN_H
#define HOMESCREEN_H

#include <stdbool.h>

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *homescreen_screen;
extern lv_obj_t *homescreen_settings_screen;

// Whether the phone-style Home screen is enabled in Settings > Home screen.
bool homescreen_enabled(void);

// Home Screen -> Now Playing swipe direction (0=off, 1=down, 2=right, 3=left, 4=up).
int homescreen_player_swipe_dir(void);
void homescreen_set_player_swipe_dir(int dir);

// Power wake/sleep hook: raises unified Home Screen lock overlay when waking
// from another task so swiping dismisses straight back to that task.
bool homescreen_wake_prepare(void);

// Build the Home screen and its dedicated Settings page. Wallpaper picking,
// cropping and blurred-artwork fallback are shared via glassbg (Appearance).
void homescreen_init(gui_config_t *cfg);

// Re-style lockscreen / homescreen now-playing pill & media host when player
// layout changes.
void homescreen_notify_player_layout(void);

// Drop borrowed cover image pointer before player.c frees it.
void homescreen_notify_cover_release(void);

// Reload Home Screen config from disk and repaint live (called by SonixLink).
void homescreen_reload_settings(void);

// External plugin hook: sets or clears a colored subline under the Home Screen
// clock (e.g. Vietnamese Lunar Calendar plugin). Pass text=="" to clear.
void homescreen_set_plugin_subline(const char *plugin_id, const char *text, uint32_t rgb_hex);

#endif /* HOMESCREEN_H */
