#ifndef GUI_J2ME_PAGE_H
#define GUI_J2ME_PAGE_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *j2mepage_screen;

void j2mepage_init(gui_config_t *cfg);
void j2mepage_open(void);

#endif /* GUI_J2ME_PAGE_H */
