#ifndef GUI_GBAPLAY_H
#define GUI_GBAPLAY_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *gbaplay_screen;

void gbaplay_init(gui_config_t *cfg);
void gbaplay_open(const char *rom_path, const char *title);
// Opens the interactive drag-and-drop button layout editor (works live paused
// mid-game or standalone from GBA settings with a preview frame).
void gbaplay_open_layout_editor(void);
// Host-simulator fallback for media keys when raw evdev is not active.
bool gbaplay_handle_key(gui_key_t key);

#endif /* GUI_GBAPLAY_H */
