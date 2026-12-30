#ifndef PULLDOWN_H
#define PULLDOWN_H

#include <stdbool.h>

#include "src/gui/shell/gui.h"

#include "lvgl/lvgl.h"

// A pull down on a page's scrolling area, with it scrolled to its top, that
// asks for `action` when the finger lets go after a quarter of the screen's
// height.
#define PULLDOWN_MAX 6
void pulldown_attach(lv_obj_t *area, gui_config_t *cfg, const char *hint, const char *release, void (*action)(void),
					 bool (*can_start)(void *user, const lv_point_t *at), void *user);

// True while a pull is followed, and for one tick afterwards.
bool pulldown_active(void);

// Turns every pull on or off; off, a press on the area is only a press.
void pulldown_set_enabled(bool on);

#endif /* PULLDOWN_H */
