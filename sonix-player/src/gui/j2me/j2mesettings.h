#ifndef GUI_J2ME_SETTINGS_H
#define GUI_J2ME_SETTINGS_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *j2mesettings_screen;

void j2mesettings_init(gui_config_t *cfg);

#endif /* GUI_J2ME_SETTINGS_H */
