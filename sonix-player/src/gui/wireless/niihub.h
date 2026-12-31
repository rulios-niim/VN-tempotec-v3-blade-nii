#ifndef NIIHUB_GUI_H
#define NIIHUB_GUI_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

// Dedicated V3 Blade Nii Web Control Hub page (Wireless -> Nii).
// Completely separated from upstream SonixLink so users clearly distinguish
// custom V3 Blade Nii web features from the standard SonixLink companion app.
extern lv_obj_t *niihub_screen;

void niihub_page_init(gui_config_t *cfg);

#endif /* NIIHUB_GUI_H */
