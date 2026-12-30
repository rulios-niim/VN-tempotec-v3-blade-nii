#ifndef TABBAR_H
#define TABBAR_H

#include <stdbool.h>

#include "lvgl/lvgl.h"

// A row of tabs in one rounded trough: the tabs fill the width between them
// and the active tab is filled with the accent.
#define TABBAR_MAX 4

typedef struct {
	lv_obj_t *bar;
	lv_obj_t *tabs[TABBAR_MAX];
	lv_obj_t *labels[TABBAR_MAX];
	int count;
	int active; // -1 for none
	int tab_height;
	const lv_font_t *font;
} tabbar_t;

lv_obj_t *tabbar_create(tabbar_t *t, lv_obj_t *parent);
lv_obj_t *tabbar_add(tabbar_t *t, const char *text, lv_event_cb_t cb, void *user);
void tabbar_set_active(tabbar_t *t, int index);
void tabbar_set_text(tabbar_t *t, int index, const char *text);
void tabbar_set_enabled(tabbar_t *t, int index, bool enabled);

#endif /* TABBAR_H */
