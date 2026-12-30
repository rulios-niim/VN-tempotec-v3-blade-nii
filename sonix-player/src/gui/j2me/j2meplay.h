#ifndef GUI_J2ME_J2MEPLAY_H
#define GUI_J2ME_J2MEPLAY_H

#include "src/gui/shell/gui.h"

extern lv_obj_t *j2meplay_screen;

void j2meplay_init(gui_config_t *cfg);
void j2meplay_open(const char *sd_root, const char *rom_path, const char *title);

#endif /* GUI_J2ME_J2MEPLAY_H */
