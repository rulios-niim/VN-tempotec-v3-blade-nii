#ifndef SCREENSAVER_VUMETER_H
#define SCREENSAVER_VUMETER_H

#include "lvgl/lvgl.h"

void vumeter_draw(lv_obj_t *parent, int w, int h);
void vumeter_release(void);

#endif /* SCREENSAVER_VUMETER_H */
