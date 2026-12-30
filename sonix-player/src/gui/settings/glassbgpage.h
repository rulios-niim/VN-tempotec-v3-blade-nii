#ifndef GLASSBGPAGE_H
#define GLASSBGPAGE_H

#include "src/gui/shell/gui.h"

#include "lvgl/lvgl.h"

// Settings > Appearance > Background & Crop/Resize: full microSD image picker
// and interactive 240x320 Crop & Resize editor for the unified wallpaper
// shared by Liquid Glass and the Home screen. See glassbg.h.

extern lv_obj_t *glassbgpage_screen;
extern lv_obj_t *glassbg_crop_screen;

void glassbgpage_init(gui_config_t *cfg);

// Open the interactive Crop & Resize editor on the currently active wallpaper
// (custom photo or default art), returning to `return_screen` on Save/Cancel.
void glassbgpage_open_crop(lv_obj_t *return_screen);

#endif /* GLASSBGPAGE_H */
