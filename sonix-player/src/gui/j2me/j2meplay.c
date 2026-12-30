#include "j2meplay.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/j2me/j2mepage.h"
#include "src/gui/j2me/j2mesettings.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/gui/shell/topbar.h"
#include "src/system/core/lang.h"
#include "src/system/j2me/j2me.h"

lv_obj_t *j2meplay_screen;

#define MAX_DISP_W 320
#define MAX_DISP_H 480
#define POLL_MS    33

static gui_config_t *play_cfg;
static int panel_w = 320;
static int panel_h = 480;

static int disp_w = 240;
static int disp_h = 320;
static uint16_t *disp_buf;
static lv_image_dsc_t disp_dsc;

static lv_obj_t *game_img;
static lv_obj_t *pad_layer;
static lv_obj_t *menu_layer;
static lv_obj_t *menu_btn;
static lv_timer_t *poll_timer;

static bool visiting_settings;
static volatile bool menu_req_flag;
static char last_sd[256];
static char last_rom[J2ME_PATH_MAX];
static char last_title[J2ME_NAME_MAX];

static void menu_open(void);
static void menu_close_resume(void);
static void quit_game(void);

static void menu_requested_from_hw(void) {
	__atomic_store_n(&menu_req_flag, true, __ATOMIC_RELEASE);
}

static void key_btn_event_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	int key = (int)(intptr_t)lv_event_get_user_data(e);
	if (code == LV_EVENT_PRESSED) {
		j2me_post_key(key, true);
	} else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
		j2me_post_key(key, false);
	}
}

static lv_obj_t *make_vbtn(lv_obj_t *parent, const char *label, int x, int y, int w, int h,
						   int key_code, lv_opa_t opa, bool accent) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_remove_style_all(btn);
	lv_obj_set_pos(btn, x, y);
	lv_obj_set_size(btn, w, h);
	lv_obj_set_style_radius(btn, h > 36 ? 10 : 8, 0);
	lv_obj_set_style_bg_color(btn, accent ? theme()->accent : lv_color_make(36, 42, 52), 0);
	lv_obj_set_style_bg_opa(btn, opa, 0);
	lv_obj_set_style_bg_color(btn, theme()->accent, LV_STATE_PRESSED);
	lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, LV_STATE_PRESSED);
	lv_obj_set_style_border_width(btn, 1, 0);
	lv_obj_set_style_border_color(btn, lv_color_white(), 0);
	lv_obj_set_style_border_opa(btn, (lv_opa_t)(opa / 4), 0);
	lv_obj_add_event_cb(btn, key_btn_event_cb, LV_EVENT_PRESSED, (void *)(intptr_t)key_code);
	lv_obj_add_event_cb(btn, key_btn_event_cb, LV_EVENT_RELEASED, (void *)(intptr_t)key_code);
	lv_obj_add_event_cb(btn, key_btn_event_cb, LV_EVENT_PRESS_LOST, (void *)(intptr_t)key_code);

	lv_obj_t *lbl = lv_label_create(btn);
	lv_label_set_text(lbl, label);
	lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(lbl, accent ? theme_on_accent() : lv_color_white(), 0);
	lv_obj_set_style_text_opa(lbl, opa > 90 ? opa : 90, 0);
	lv_obj_center(lbl);
	return btn;
}

static void pointer_cb(lv_event_t *e) {
	if (!game_img) return;
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;
	lv_point_t pt;
	lv_indev_get_point(indev, &pt);
	lv_area_t area;
	lv_obj_get_coords(game_img, &area);
	int fw = j2me_fb_w();
	int fh = j2me_fb_h();
	int rw = lv_area_get_width(&area);
	int rh = lv_area_get_height(&area);
	if (rw <= 0 || rh <= 0) return;
	int lx = (pt.x - area.x1) * fw / rw;
	int ly = (pt.y - area.y1) * fh / rh;
	int et = (code == LV_EVENT_PRESSED) ? 0 : (code == LV_EVENT_PRESSING ? 2 : 1);
	j2me_post_pointer(et, lx, ly);
}

static void menu_btn_cb(lv_event_t *e) {
	(void)e;
	menu_open();
}

static void rebuild_layout(void) {
	if (!j2meplay_screen) return;

	int mask = j2me_vpad_mask();
	static const lv_opa_t OPAS[4] = {240, 178, 115, 64};
	lv_opa_t opa = OPAS[j2me_vpad_opacity_idx()];

	bool show_dpad = (mask & J2ME_VPAD_DPAD) != 0;
	bool show_soft = (mask & J2ME_VPAD_SOFT) != 0;
	bool show_ok = (mask & J2ME_VPAD_OK) != 0;
	bool show_num = (mask & J2ME_VPAD_NUMPAD) != 0;
	bool any_pad = show_dpad || show_soft || show_ok || show_num;

	int pad_h = 0;
	if (any_pad) {
		if (show_num) pad_h = 216;
		else if (show_dpad && show_soft) pad_h = 160;
		else if (show_dpad) pad_h = 132;
		else pad_h = 46;
	}

	int avail_h = panel_h - pad_h - (any_pad ? 4 : 0);
	if (avail_h < 160) avail_h = 160;

	int fw = j2me_fb_w();
	int fh = j2me_fb_h();
	int sm = j2me_screen_mode();

	if (sm == 2 && fw <= panel_w && fh <= avail_h) {
		disp_w = fw;
		disp_h = fh;
	} else {
		// Fit keeping aspect ratio inside panel_w x avail_h.
		disp_w = panel_w;
		disp_h = (panel_w * fh) / fw;
		if (disp_h > avail_h) {
			disp_h = avail_h;
			disp_w = (avail_h * fw) / fh;
		}
		if (disp_w > MAX_DISP_W) disp_w = MAX_DISP_W;
		if (disp_h > MAX_DISP_H) disp_h = MAX_DISP_H;
	}
	if (disp_w < 64) disp_w = 64;
	if (disp_h < 64) disp_h = 64;

	int gx = (panel_w - disp_w) / 2;
	int gy = any_pad ? ((avail_h - disp_h) / 2) : ((panel_h - disp_h) / 2);
	if (gy < 0) gy = 0;

	if (game_img) {
		lv_obj_set_pos(game_img, gx, gy);
		lv_obj_set_size(game_img, disp_w, disp_h);
		memset(disp_buf, 0, (size_t)MAX_DISP_W * MAX_DISP_H * 2u);
		disp_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
		disp_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
		disp_dsc.header.w = (uint32_t)disp_w;
		disp_dsc.header.h = (uint32_t)disp_h;
		disp_dsc.header.stride = (uint32_t)(disp_w * 2);
		disp_dsc.data_size = (uint32_t)(disp_w * disp_h * 2);
		disp_dsc.data = (const uint8_t *)disp_buf;
		lv_image_set_src(game_img, &disp_dsc);
	}

	if (pad_layer) {
		lv_obj_clean(pad_layer);
		lv_obj_set_pos(pad_layer, 0, panel_h - pad_h);
		lv_obj_set_size(pad_layer, panel_w, pad_h);
		lv_obj_set_hidden(pad_layer, !any_pad);

		if (any_pad) {
			int y_top = 4;
			if (show_soft) {
				make_vbtn(pad_layer, "L", 8, y_top, 82, 32, J2ME_KEY_SOFT_LEFT, opa, false);
				if (show_ok) {
					make_vbtn(pad_layer, "OK", 119, y_top, 82, 32, J2ME_KEY_FIRE, opa, true);
				}
				make_vbtn(pad_layer, "R", panel_w - 90, y_top, 82, 32, J2ME_KEY_SOFT_RIGHT, opa, false);
				y_top += 38;
			} else if (show_ok && !show_dpad && !show_num) {
				make_vbtn(pad_layer, "OK", (panel_w - 110) / 2, y_top, 110, 36, J2ME_KEY_FIRE, opa, true);
				y_top += 42;
			}

			int bot_h = pad_h - y_top - 4;
			if (show_dpad && show_num) {
				// D-Pad left side (148 px), 3x4 T9 numpad right side (156 px).
				int dx = 6, dy = y_top + (bot_h - 144) / 2;
				if (dy < y_top) dy = y_top;
				make_vbtn(pad_layer, "^", dx + 48, dy, 46, 44, J2ME_KEY_UP, opa, false);
				make_vbtn(pad_layer, "<", dx, dy + 48, 46, 44, J2ME_KEY_LEFT, opa, false);
				make_vbtn(pad_layer, "O", dx + 48, dy + 48, 46, 44, J2ME_KEY_FIRE, opa, show_ok);
				make_vbtn(pad_layer, ">", dx + 96, dy + 48, 46, 44, J2ME_KEY_RIGHT, opa, false);
				make_vbtn(pad_layer, "v", dx + 48, dy + 96, 46, 44, J2ME_KEY_DOWN, opa, false);

				static const char *const NUM_LBL[12] = {"1","2","3","4","5","6","7","8","9","*","0","#"};
				static const int NUM_KEY[12] = {
					J2ME_KEY_1, J2ME_KEY_2, J2ME_KEY_3,
					J2ME_KEY_4, J2ME_KEY_5, J2ME_KEY_6,
					J2ME_KEY_7, J2ME_KEY_8, J2ME_KEY_9,
					J2ME_KEY_STAR, J2ME_KEY_0, J2ME_KEY_POUND,
				};
				int nx0 = 158, ny0 = y_top + (bot_h - 160) / 2;
				if (ny0 < y_top) ny0 = y_top;
				int bw = 48, bh = 36, gx2 = 4, gy2 = 4;
				for (int i = 0; i < 12; i++) {
					int r = i / 3, c = i % 3;
					make_vbtn(pad_layer, NUM_LBL[i], nx0 + c * (bw + gx2), ny0 + r * (bh + gy2), bw, bh, NUM_KEY[i], opa, false);
				}
			} else if (show_dpad) {
				int dx = (panel_w - 156) / 2;
				int dy = y_top + (bot_h - 114) / 2;
				if (dy < y_top) dy = y_top;
				make_vbtn(pad_layer, "^", dx + 54, dy, 48, 36, J2ME_KEY_UP, opa, false);
				make_vbtn(pad_layer, "<", dx, dy + 38, 48, 36, J2ME_KEY_LEFT, opa, false);
				if (show_ok) make_vbtn(pad_layer, "OK", dx + 54, dy + 38, 48, 36, J2ME_KEY_FIRE, opa, true);
				make_vbtn(pad_layer, ">", dx + 108, dy + 38, 48, 36, J2ME_KEY_RIGHT, opa, false);
				make_vbtn(pad_layer, "v", dx + 54, dy + 76, 48, 36, J2ME_KEY_DOWN, opa, false);
			} else if (show_num) {
				static const char *const NUM_LBL[12] = {"1","2","3","4","5","6","7","8","9","*","0","#"};
				static const int NUM_KEY[12] = {
					J2ME_KEY_1, J2ME_KEY_2, J2ME_KEY_3,
					J2ME_KEY_4, J2ME_KEY_5, J2ME_KEY_6,
					J2ME_KEY_7, J2ME_KEY_8, J2ME_KEY_9,
					J2ME_KEY_STAR, J2ME_KEY_0, J2ME_KEY_POUND,
				};
				int bw = 88, bh = 36, gx2 = 8, gy2 = 4;
				int nx0 = (panel_w - (bw * 3 + gx2 * 2)) / 2;
				int ny0 = y_top + (bot_h - (bh * 4 + gy2 * 3)) / 2;
				if (ny0 < y_top) ny0 = y_top;
				for (int i = 0; i < 12; i++) {
					int r = i / 3, c = i % 3;
					make_vbtn(pad_layer, NUM_LBL[i], nx0 + c * (bw + gx2), ny0 + r * (bh + gy2), bw, bh, NUM_KEY[i], opa, false);
				}
			}
		}
	}

	if (menu_btn) {
		lv_obj_move_foreground(menu_btn);
	}
}

static void scale_blit(const uint16_t *src, int sw, int sh, uint16_t *dst, int dw, int dh) {
	for (int y = 0; y < dh; y++) {
		int sy = (y * sh) / dh;
		const uint16_t *srow = src + (size_t)sy * (size_t)sw;
		uint16_t *drow = dst + (size_t)y * (size_t)dw;
		for (int x = 0; x < dw; x++) {
			int sx = (x * sw) / dw;
			drow[x] = srow[sx];
		}
	}
}

static void poll_cb(lv_timer_t *t) {
	(void)t;
	if (__atomic_exchange_n(&menu_req_flag, false, __ATOMIC_ACQ_REL)) {
		menu_open();
		return;
	}
	if (!j2me_running()) {
		if (j2me_failed()) {
			toast_error("j2me_launch_failed");
		}
		quit_game();
		return;
	}
	if (j2me_present()) {
		const uint16_t *src = j2me_screen();
		if (src && disp_buf) {
			scale_blit(src, j2me_fb_w(), j2me_fb_h(), disp_buf, disp_w, disp_h);
			lv_obj_invalidate(game_img);
		}
	}
}

static void menu_open(void) {
	if (!menu_layer || !lv_obj_is_hidden(menu_layer)) return;
	j2me_set_input_capture(false, NULL);
	j2me_set_paused(true);
	lv_obj_set_hidden(menu_layer, false);
	lv_obj_move_foreground(menu_layer);
}

static void menu_close_resume(void) {
	if (menu_layer) lv_obj_set_hidden(menu_layer, true);
	j2me_set_paused(false);
	j2me_set_input_capture(true, menu_requested_from_hw);
}

static void resume_cb(lv_event_t *e) {
	(void)e;
	menu_close_resume();
}

static void settings_cb(lv_event_t *e) {
	(void)e;
	visiting_settings = true;
	if (menu_layer) lv_obj_set_hidden(menu_layer, true);
	if (poll_timer) lv_timer_pause(poll_timer);
	if (j2mesettings_screen) switch_screen(j2mesettings_screen);
}

static void quit_cb(lv_event_t *e) {
	(void)e;
	quit_game();
}

static void quit_game(void) {
	if (poll_timer) lv_timer_pause(poll_timer);
	j2me_set_input_capture(false, NULL);
	if (menu_layer) lv_obj_set_hidden(menu_layer, true);
	j2me_stop();
	back_btn_force_hidden(false);
	topbar_set_hidden(false);
	if (j2mepage_screen) switch_screen(j2mepage_screen);
}

static lv_obj_t *make_menu_row(lv_obj_t *card, const char *key, lv_event_cb_t cb) {
	lv_obj_t *btn = lv_btn_create(card);
	lv_obj_set_size(btn, lv_pct(100), 42);
	lv_obj_add_style(btn, &theme_style_card, 0);
	lv_obj_add_style(btn, &theme_style_card_pressed, LV_STATE_PRESSED);
	lv_obj_set_style_bg_color(btn, theme()->surface_pressed, 0);
	lv_obj_set_style_radius(btn, 10, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *lbl = lv_label_create(btn);
	lv_label_set_text(lbl, tr(key));
	lv_obj_add_style(lbl, &theme_style_text, 0);
	lv_obj_set_style_text_font(lbl, &font_ui_16, 0);
	lv_obj_center(lbl);
	return btn;
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	topbar_set_hidden(true);
	back_btn_force_hidden(true);
	if (visiting_settings) {
		visiting_settings = false;
		rebuild_layout();
		menu_close_resume();
		if (poll_timer) lv_timer_resume(poll_timer);
		return;
	}
	rebuild_layout();
	if (!j2me_running()) {
		if (!j2me_start(last_sd, last_rom, last_title)) {
			toast_error("j2me_launch_failed");
			back_btn_force_hidden(false);
			topbar_set_hidden(false);
			if (j2mepage_screen) switch_screen(j2mepage_screen);
			return;
		}
	}
	j2me_set_paused(false);
	j2me_set_input_capture(true, menu_requested_from_hw);
	if (poll_timer) lv_timer_resume(poll_timer);
}

static void screen_unloaded_cb(lv_event_t *e) {
	(void)e;
	if (!visiting_settings) {
		j2me_set_input_capture(false, NULL);
		if (poll_timer) lv_timer_pause(poll_timer);
		back_btn_force_hidden(false);
		topbar_set_hidden(false);
	}
}

void j2meplay_init(gui_config_t *cfg) {
	play_cfg = cfg;
	panel_w = cfg->screen_width > 0 ? cfg->screen_width : 320;
	panel_h = cfg->screen_height > 0 ? cfg->screen_height : 480;

	j2meplay_screen = lv_obj_create(NULL);
	lv_obj_remove_style_all(j2meplay_screen);
	lv_obj_set_size(j2meplay_screen, panel_w, panel_h);
	lv_obj_set_style_bg_color(j2meplay_screen, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(j2meplay_screen, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(j2meplay_screen, false);

	disp_buf = calloc(1, (size_t)MAX_DISP_W * MAX_DISP_H * 2u);

	game_img = lv_image_create(j2meplay_screen);
	lv_obj_set_clickable(game_img, true);
	lv_obj_add_event_cb(game_img, pointer_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(game_img, pointer_cb, LV_EVENT_PRESSING, NULL);
	lv_obj_add_event_cb(game_img, pointer_cb, LV_EVENT_RELEASED, NULL);

	pad_layer = lv_obj_create(j2meplay_screen);
	lv_obj_remove_style_all(pad_layer);
	lv_obj_set_style_bg_color(pad_layer, lv_color_make(10, 12, 16), 0);
	lv_obj_set_style_bg_opa(pad_layer, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(pad_layer, false);

	// Compact floating Menu pill in top-right corner.
	menu_btn = lv_btn_create(j2meplay_screen);
	lv_obj_remove_style_all(menu_btn);
	lv_obj_set_pos(menu_btn, panel_w - 54, 6);
	lv_obj_set_size(menu_btn, 48, 24);
	lv_obj_set_style_radius(menu_btn, 12, 0);
	lv_obj_set_style_bg_color(menu_btn, lv_color_make(20, 24, 32), 0);
	lv_obj_set_style_bg_opa(menu_btn, 170, 0);
	lv_obj_add_event_cb(menu_btn, menu_btn_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *ml = lv_label_create(menu_btn);
	lv_label_set_text(ml, "MENU");
	lv_obj_set_style_text_font(ml, &font_ui_14, 0);
	lv_obj_set_style_text_color(ml, lv_color_white(), 0);
	lv_obj_center(ml);

	// Pause menu overlay.
	menu_layer = lv_obj_create(j2meplay_screen);
	lv_obj_remove_style_all(menu_layer);
	lv_obj_set_size(menu_layer, panel_w, panel_h);
	lv_obj_set_style_bg_color(menu_layer, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(menu_layer, LV_OPA_60, 0);
	lv_obj_set_clickable(menu_layer, true);
	lv_obj_set_hidden(menu_layer, true);
	lv_obj_add_event_cb(menu_layer, resume_cb, LV_EVENT_CLICKED, NULL);

	lv_obj_t *card = lv_obj_create(menu_layer);
	lv_obj_set_size(card, 230, LV_SIZE_CONTENT);
	lv_obj_center(card);
	lv_obj_add_style(card, &theme_style_screen, 0);
	lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(card, 14, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, 12, 0);
	lv_obj_set_style_pad_row(card, 8, 0);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_scrollable(card, false);

	make_menu_row(card, "gba_resume", resume_cb);
	make_menu_row(card, "j2me_settings", settings_cb);
	make_menu_row(card, "gba_quit", quit_cb);

	poll_timer = lv_timer_create(poll_cb, POLL_MS, NULL);
	lv_timer_pause(poll_timer);

	lv_obj_add_event_cb(j2meplay_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(j2meplay_screen, screen_unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
}

void j2meplay_open(const char *sd_root, const char *rom_path, const char *title) {
	if (!j2meplay_screen || !rom_path || !rom_path[0]) return;
	snprintf(last_sd, sizeof(last_sd), "%s", sd_root ? sd_root : "");
	snprintf(last_rom, sizeof(last_rom), "%s", rom_path);
	snprintf(last_title, sizeof(last_title), "%s", (title && title[0]) ? title : "J2ME");
	visiting_settings = false;
	switch_screen(j2meplay_screen);
}
