#ifndef GUI_GAMES_SUDOKU_H
#define GUI_GAMES_SUDOKU_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

extern lv_obj_t *sudoku_screen;

void sudoku_init(gui_config_t *cfg);
void sudoku_open(void);

#endif /* GUI_GAMES_SUDOKU_H */
