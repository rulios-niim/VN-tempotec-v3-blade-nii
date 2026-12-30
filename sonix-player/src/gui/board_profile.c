// Board profile for the TempoTec V1.
//
// This fork builds for the TempoTec Variations V1 and for nothing else. The
// profile used to be a runtime choice -- BOARD=tempotec_v1 here, BOARD=hiby_r1
// or BOARD=hiby_r3proii there, a 480-pixel layout behind every compact/regular
// pair -- and it is not one any more: one board, one panel, one set of sizes.

#include "src/gui/board_profile.h"

#include "src/gui/fonts/fonts.h"

bool bp_is_tempotec_v1(void) {
	// Kept true so compact TempoTec helpers stay enabled while scaling to the
	// TempoTec V3 Blaze's 320x480 panel.
	return true;
}

int bp_screen_w(void) { return 320; }
int bp_screen_h(void) { return 480; }
int bp_padding(void) { return 10; }
int bp_status_bar_h(void) { return 28; }
int bp_tile_radius(void) { return 12; }
int bp_screen_corner_radius(void) { return 0; }
int bp_header_button_size(void) { return 42; }
int bp_header_button_gap(void) { return 6; }

int bp_pick(int compact, int regular) {
	return compact + (regular - compact) / 3;
}

const lv_font_t *bp_title_font(void) { return &font_player_title; }
const lv_font_t *bp_artist_font(void) { return &font_player_artist; }
const lv_font_t *bp_time_font(void) { return &font_ui_14; }
const lv_font_t *bp_tile_label_font(void) { return &font_ui_16; }
const lv_font_t *bp_queue_label_font(void) { return &font_ui_16; }
const lv_font_t *bp_format_label_font(void) { return &font_ui_14; }
