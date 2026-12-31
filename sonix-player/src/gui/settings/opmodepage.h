#ifndef OPMODEPAGE_H
#define OPMODEPAGE_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *opmodepage_screen;

void opmodepage_init(gui_config_t *cfg);
void opmodepage_refresh(void);

#endif /* OPMODEPAGE_H */
