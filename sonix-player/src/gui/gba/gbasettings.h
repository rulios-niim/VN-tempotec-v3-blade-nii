#ifndef GUI_GBASETTINGS_H
#define GUI_GBASETTINGS_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *gbasettings_screen;

void gbasettings_init(gui_config_t *cfg);

#endif /* GUI_GBASETTINGS_H */
