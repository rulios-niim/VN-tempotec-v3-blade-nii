#ifndef EXTPLUGINSPAGE_H
#define EXTPLUGINSPAGE_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *extpluginspage_screen;

void extpluginspage_init(gui_config_t *cfg);
void extpluginspage_populate_list(lv_obj_t *list);
void extpluginspage_refresh_all(void);
void extpluginspage_rescan_and_refresh(void);

#endif /* EXTPLUGINSPAGE_H */
