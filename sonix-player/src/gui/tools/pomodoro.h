#ifndef GUI_TOOLS_POMODORO_H
#define GUI_TOOLS_POMODORO_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *pomodoro_screen;

void pomodoro_init(gui_config_t *cfg);

#endif /* GUI_TOOLS_POMODORO_H */
