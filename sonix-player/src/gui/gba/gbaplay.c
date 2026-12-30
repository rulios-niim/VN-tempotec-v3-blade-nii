#include "gbaplay.h"

#include "lvgl/src/misc/lv_timer_private.h"

#include <stdio.h>
#include <string.h>

#include "lvgl/lvgl.h"

#include "src/gba/gbacore.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/gba/gbasettings.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/gui/shell/topbar.h"
#include "src/gui/shell/volume_overlay.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"
#include "src/system/gba/gba.h"
#include "src/system/gearboy/gbinput.h"

lv_obj_t *gbaplay_screen;

#define POLL_MS          16
#define GAME_REFRESH_MS  16
#define MENU_DEAF_MS     350
#define MEDIA_PULSE_MS   100

enum {
	CTRL_DPAD = 0,
	CTRL_A,
	CTRL_B,
	CTRL_L,
	CTRL_R,
	CTRL_SS, // Start + Select bar
	CTRL_COUNT,
};

static const char *const CTRL_NAMES[CTRL_COUNT] = {"dpad", "a", "b", "l", "r", "ss"};

typedef struct {
	int x, y, w, h;
	bool visible;
} ctrl_rect_t;

typedef struct {
	gba_orient_t orient;
	int game_x, game_y, game_w, game_h;
	int btn_scale_pct;
	int opacity_idx; // 0=100%, 1=70%, 2=45%, 3=25%, 4=hidden
	bool hide_mapped;
	ctrl_rect_t ctrl[CTRL_COUNT];
} gba_layout_t;

static int panel_w = 320;
static int panel_h = 480;
static uint32_t saved_refresh_ms;

static lv_obj_t *preview_box;
static lv_obj_t *preview_label;
static lv_obj_t *pause_veil;
static lv_obj_t *veil_label;
static lv_obj_t *game_image;
static lv_obj_t *controls_layer;
static lv_obj_t *ctrl_objs[CTRL_COUNT];
static lv_obj_t *menu_zone_obj;
static lv_obj_t *menu_pill_btn;
static lv_obj_t *menu_layer;
static lv_obj_t *menu_thumb_img;
static lv_image_dsc_t menu_thumb_dsc;
static uint16_t menu_thumb_buf[120 * 80];
static lv_obj_t *edit_bar;
static lv_timer_t *poll_timer;

static lv_image_dsc_t game_dsc;
static uint32_t last_frame;
static uint32_t menu_opened_ms;
static bool waiting_for_state;
static bool visiting_settings;
static bool edit_mode;
static bool edit_standalone;
static bool edit_from_menu;

static char pending_rom[512];
static char pending_title[GBA_TITLE_MAX];

static gba_layout_t cur_layout;
static uint16_t fallback_keys;

// Host-simulator media key pulse state (used when raw evdev is unavailable).
static uint32_t overlay_until[GBA_HW_COUNT];
static bool overlay_active[GBA_HW_COUNT];

static void menu_open(void);
static void menu_close_and_resume(void);
static void rebuild_layout(void);
static void grab_glass(void);

static const char *orient_prefix(gba_orient_t o) {
	if (o == GBA_ORIENT_LANDSCAPE_90) return "l90";
	if (o == GBA_ORIENT_LANDSCAPE_270) return "l270";
	return "p";
}

static int scale_dim(int base, int pct) {
	int v = (base * pct + 50) / 100;
	return v < 18 ? 18 : v;
}

static lv_opa_t opacity_from_idx(int idx) {
	static const lv_opa_t TABLE[5] = {255, 178, 115, 64, 0};
	if (idx < 0) idx = 0;
	if (idx > 4) idx = 4;
	return TABLE[idx];
}

static void refresh_period_set(uint32_t ms) {
	lv_display_t *disp = lv_display_get_default();
	lv_timer_t *timer = disp ? lv_display_get_refr_timer(disp) : NULL;
	if (!timer) return;
	if (!saved_refresh_ms) saved_refresh_ms = timer->period;
	lv_timer_set_period(timer, ms);
}

static void refresh_period_restore(void) {
	lv_display_t *disp = lv_display_get_default();
	lv_timer_t *timer = disp ? lv_display_get_refr_timer(disp) : NULL;
	if (!timer || !saved_refresh_ms) return;
	lv_timer_set_period(timer, saved_refresh_ms);
	saved_refresh_ms = 0;
}

static int clamp_int(int v, int lo, int hi) {
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}

static void compute_game_rect(gba_layout_t *L) {
	if (L->orient == GBA_ORIENT_PORTRAIT) {
		static const int PW[5] = {240, 320, 320, 320, 320};
		static const int PH[5] = {160, 213, 246, 280, 340};
		int sz = clamp_int((int)config_get_int("gba", "screen_size_p", 1), 0, 4);
		int y_off = clamp_int((int)config_get_int("gba", "screen_y_off", 0), 0, 40);
		L->game_w = PW[sz] <= panel_w ? PW[sz] : panel_w;
		L->game_h = PH[sz] <= panel_h ? PH[sz] : panel_h;
		L->game_x = (panel_w - L->game_w) / 2;
		L->game_y = clamp_int(y_off, 0, panel_h - L->game_h);
	} else {
		// Landscape dimensions are stored in portrait framebuffer coordinates
		// (width x height); 320x480 corresponds to 2x pixel-perfect 480x320.
		static const int LW[3] = {256, 288, 320};
		static const int LH[3] = {384, 432, 480};
		int sz = clamp_int((int)config_get_int("gba", "screen_size_l", 2), 0, 2);
		L->game_w = LW[sz] <= panel_w ? LW[sz] : panel_w;
		L->game_h = LH[sz] <= panel_h ? LH[sz] : panel_h;
		L->game_x = (panel_w - L->game_w) / 2;
		L->game_y = (panel_h - L->game_h) / 2;
	}
}

static void default_ctrl_pos(gba_orient_t orient, int id, int w, int h, int *ox, int *oy) {
	if (orient == GBA_ORIENT_PORTRAIT) {
		switch (id) {
		case CTRL_DPAD: *ox = 12;              *oy = panel_h - 50 - h; break;
		case CTRL_A:    *ox = panel_w - 14 - w; *oy = panel_h - 106 - h; break;
		case CTRL_B:    *ox = panel_w - 74 - w; *oy = panel_h - 56 - h; break;
		case CTRL_L:    *ox = 12;              *oy = 230; break;
		case CTRL_R:    *ox = panel_w - 12 - w; *oy = 230; break;
		case CTRL_SS:
		default:        *ox = (panel_w - w) / 2; *oy = panel_h - 10 - h; break;
		}
	} else if (orient == GBA_ORIENT_LANDSCAPE_90) {
		// Held 90° CCW: top edge points LEFT; viewer bottom is small x,
		// viewer left is small y, viewer right is large y.
		switch (id) {
		case CTRL_DPAD: *ox = 18;               *oy = 20; break;
		case CTRL_A:    *ox = 96;               *oy = panel_h - 18 - h; break;
		case CTRL_B:    *ox = 32;               *oy = panel_h - 68 - h; break;
		case CTRL_L:    *ox = panel_w - 12 - w; *oy = 16; break;
		case CTRL_R:    *ox = panel_w - 12 - w; *oy = panel_h - 16 - h; break;
		case CTRL_SS:
		default:        *ox = 10;               *oy = (panel_h - h) / 2; break;
		}
	} else {
		// Held 270° CW: top edge points RIGHT; viewer bottom is large x,
		// viewer left is large y, viewer right is small y.
		switch (id) {
		case CTRL_DPAD: *ox = panel_w - 18 - w; *oy = panel_h - 20 - h; break;
		case CTRL_A:    *ox = panel_w - 96 - w; *oy = 18; break;
		case CTRL_B:    *ox = panel_w - 32 - w; *oy = 68; break;
		case CTRL_L:    *ox = 12;               *oy = panel_h - 16 - h; break;
		case CTRL_R:    *ox = 12;               *oy = 16; break;
		case CTRL_SS:
		default:        *ox = panel_w - 10 - w; *oy = (panel_h - h) / 2; break;
		}
	}
	*ox = clamp_int(*ox, 0, panel_w - w);
	*oy = clamp_int(*oy, 0, panel_h - h);
}

static bool ctrl_is_hidden_by_mapping(int id, bool hide_mapped) {
	if (!hide_mapped) return false;
	switch (id) {
	case CTRL_A:  return gba_hw_is_mapped_to(GBA_HW_A);
	case CTRL_B:  return gba_hw_is_mapped_to(GBA_HW_B);
	case CTRL_L:  return gba_hw_is_mapped_to(GBA_HW_L);
	case CTRL_R:  return gba_hw_is_mapped_to(GBA_HW_R);
	case CTRL_SS: return gba_hw_is_mapped_to(GBA_HW_START) && gba_hw_is_mapped_to(GBA_HW_SELECT);
	default:      return false;
	}
}

static void load_layout(gba_layout_t *L) {
	memset(L, 0, sizeof(*L));
	int o = clamp_int((int)config_get_int("gba", "orient", 0), 0, 2);
	L->orient = (gba_orient_t)o;
	L->btn_scale_pct = clamp_int((int)config_get_int("gba", "btn_scale", 100), 85, 130);
	L->opacity_idx = clamp_int((int)config_get_int("gba", "btn_opacity", 1), 0, 4);
	L->hide_mapped = config_get_int("gba", "hide_mapped", 1) != 0;
	int vis_mask = (int)config_get_int("gba", "ctrl_vis_mask", 0x3F);

	compute_game_rect(L);

	bool portrait = (L->orient == GBA_ORIENT_PORTRAIT);
	int base_w[CTRL_COUNT] = {114, 56, 56, portrait ? 58 : 34, portrait ? 58 : 34, portrait ? 136 : 30};
	int base_h[CTRL_COUNT] = {114, 56, 56, portrait ? 34 : 58, portrait ? 34 : 58, portrait ? 30 : 120};
	const char *pfx = orient_prefix(L->orient);

	for (int i = 0; i < CTRL_COUNT; i++) {
		int w = scale_dim(base_w[i], L->btn_scale_pct);
		int h = scale_dim(base_h[i], L->btn_scale_pct);
		if (w > panel_w) w = panel_w;
		if (h > panel_h) h = panel_h;

		int dx = 0, dy = 0;
		default_ctrl_pos(L->orient, i, w, h, &dx, &dy);

		char kx[32], ky[32];
		snprintf(kx, sizeof(kx), "%s_%s_x", pfx, CTRL_NAMES[i]);
		snprintf(ky, sizeof(ky), "%s_%s_y", pfx, CTRL_NAMES[i]);
		int sx = (int)config_get_int("gba", kx, -1);
		int sy = (int)config_get_int("gba", ky, -1);

		L->ctrl[i].x = clamp_int(sx >= 0 ? sx : dx, 0, panel_w - w);
		L->ctrl[i].y = clamp_int(sy >= 0 ? sy : dy, 0, panel_h - h);
		L->ctrl[i].w = w;
		L->ctrl[i].h = h;
		L->ctrl[i].visible = ((vis_mask & (1 << i)) != 0) && !ctrl_is_hidden_by_mapping(i, L->hide_mapped);
	}
}

static void save_ctrl_positions(void) {
	const char *pfx = orient_prefix(cur_layout.orient);
	for (int i = 0; i < CTRL_COUNT; i++) {
		char kx[32], ky[32];
		snprintf(kx, sizeof(kx), "%s_%s_x", pfx, CTRL_NAMES[i]);
		snprintf(ky, sizeof(ky), "%s_%s_y", pfx, CTRL_NAMES[i]);
		config_set_int("gba", kx, cur_layout.ctrl[i].x);
		config_set_int("gba", ky, cur_layout.ctrl[i].y);
	}
	config_save();
}

static void reset_ctrl_positions(void) {
	const char *pfx = orient_prefix(cur_layout.orient);
	for (int i = 0; i < CTRL_COUNT; i++) {
		char kx[32], ky[32];
		snprintf(kx, sizeof(kx), "%s_%s_x", pfx, CTRL_NAMES[i]);
		snprintf(ky, sizeof(ky), "%s_%s_y", pfx, CTRL_NAMES[i]);
		config_set_int("gba", kx, -1);
		config_set_int("gba", ky, -1);
	}
	config_save();
	rebuild_layout();
}

static void menu_rect(int *ox, int *oy, int *ow, int *oh) {
	int w = cur_layout.game_w * 36 / 100;
	int h = cur_layout.game_h * 36 / 100;
	if (w < 84) w = 84;
	if (h < 72) h = 72;
	*ow = w;
	*oh = h;
	*ox = cur_layout.game_x + (cur_layout.game_w - w) / 2;
	*oy = cur_layout.game_y + (cur_layout.game_h - h) / 2;
}

static void menu_pill_rect(int *ox, int *oy, int *ow, int *oh) {
	if (cur_layout.orient == GBA_ORIENT_PORTRAIT) {
		*ow = 88;
		*oh = 28;
		*ox = (panel_w - *ow) / 2;
		*oy = clamp_int(cur_layout.game_y + cur_layout.game_h + 12, 4, panel_h - *oh - 4);
	} else {
		*ow = 56;
		*oh = 24;
		*ox = (panel_w - *ow) / 2;
		*oy = 4;
	}
}

static uint16_t dpad_cell_keys(gba_orient_t orient, int row, int col) {
	uint16_t m = 0;
	if (orient == GBA_ORIENT_PORTRAIT) {
		if (row == 0) m |= GBA_KEY_UP;
		if (row == 2) m |= GBA_KEY_DOWN;
		if (col == 0) m |= GBA_KEY_LEFT;
		if (col == 2) m |= GBA_KEY_RIGHT;
	} else if (orient == GBA_ORIENT_LANDSCAPE_90) {
		// 90° CCW: viewer UP is +x (col 2), viewer RIGHT is +y (row 2).
		if (col == 2) m |= GBA_KEY_UP;
		if (col == 0) m |= GBA_KEY_DOWN;
		if (row == 0) m |= GBA_KEY_LEFT;
		if (row == 2) m |= GBA_KEY_RIGHT;
	} else {
		// 270° CW: viewer UP is -x (col 0), viewer RIGHT is -y (row 0).
		if (col == 0) m |= GBA_KEY_UP;
		if (col == 2) m |= GBA_KEY_DOWN;
		if (row == 2) m |= GBA_KEY_LEFT;
		if (row == 0) m |= GBA_KEY_RIGHT;
	}
	return m;
}

static int build_zones(gbinput_zone_t *out, int max) {
	int n = 0;
	// D-pad 3x3 cells (center skipped).
	if (cur_layout.ctrl[CTRL_DPAD].visible) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_DPAD];
		int cw = r->w / 3;
		int ch = r->h / 3;
		for (int row = 0; row < 3; row++) {
			for (int col = 0; col < 3; col++) {
				uint16_t k = dpad_cell_keys(cur_layout.orient, row, col);
				if (!k || n >= max) continue;
				int zx = r->x + col * cw;
				int zy = r->y + row * ch;
				int zw = (col == 2) ? (r->w - 2 * cw) : cw;
				int zh = (row == 2) ? (r->h - 2 * ch) : ch;
				out[n++] = (gbinput_zone_t){zx, zy, zw, zh, k};
			}
		}
	}
	if (cur_layout.ctrl[CTRL_A].visible && n < max) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_A];
		out[n++] = (gbinput_zone_t){r->x, r->y, r->w, r->h, GBA_KEY_A};
	}
	if (cur_layout.ctrl[CTRL_B].visible && n < max) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_B];
		out[n++] = (gbinput_zone_t){r->x, r->y, r->w, r->h, GBA_KEY_B};
	}
	if (cur_layout.ctrl[CTRL_L].visible && n < max) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_L];
		out[n++] = (gbinput_zone_t){r->x, r->y, r->w, r->h, GBA_KEY_L};
	}
	if (cur_layout.ctrl[CTRL_R].visible && n < max) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_R];
		out[n++] = (gbinput_zone_t){r->x, r->y, r->w, r->h, GBA_KEY_R};
	}
	if (cur_layout.ctrl[CTRL_SS].visible && n < max) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_SS];
		if (cur_layout.orient == GBA_ORIENT_PORTRAIT) {
			int hw = r->w / 2;
			if (!gba_hw_is_mapped_to(GBA_HW_SELECT) || !cur_layout.hide_mapped) {
				out[n++] = (gbinput_zone_t){r->x, r->y, hw, r->h, GBA_KEY_SELECT};
			}
			if ((!gba_hw_is_mapped_to(GBA_HW_START) || !cur_layout.hide_mapped) && n < max) {
				out[n++] = (gbinput_zone_t){r->x + hw, r->y, r->w - hw, r->h, GBA_KEY_START};
			}
		} else if (cur_layout.orient == GBA_ORIENT_LANDSCAPE_90) {
			int hh = r->h / 2;
			if (!gba_hw_is_mapped_to(GBA_HW_SELECT) || !cur_layout.hide_mapped) {
				out[n++] = (gbinput_zone_t){r->x, r->y, r->w, hh, GBA_KEY_SELECT};
			}
			if ((!gba_hw_is_mapped_to(GBA_HW_START) || !cur_layout.hide_mapped) && n < max) {
				out[n++] = (gbinput_zone_t){r->x, r->y + hh, r->w, r->h - hh, GBA_KEY_START};
			}
		} else {
			int hh = r->h / 2;
			if (!gba_hw_is_mapped_to(GBA_HW_START) || !cur_layout.hide_mapped) {
				out[n++] = (gbinput_zone_t){r->x, r->y, r->w, hh, GBA_KEY_START};
			}
			if ((!gba_hw_is_mapped_to(GBA_HW_SELECT) || !cur_layout.hide_mapped) && n < max) {
				out[n++] = (gbinput_zone_t){r->x, r->y + hh, r->w, r->h - hh, GBA_KEY_SELECT};
			}
		}
	}
	if (n < max) {
		int mx, my, mw, mh;
		menu_rect(&mx, &my, &mw, &mh);
		out[n++] = (gbinput_zone_t){mx, my, mw, mh, GBINPUT_KEY_MENU};
	}
	if (n < max) {
		int px, py, pw, ph;
		menu_pill_rect(&px, &py, &pw, &ph);
		out[n++] = (gbinput_zone_t){px, py, pw, ph, GBINPUT_KEY_MENU};
	}
	return n;
}

static void menu_on_gui_thread(void *unused) {
	(void)unused;
	menu_open();
}

static void menu_requested(void) { gui_post(menu_on_gui_thread, NULL); }

static void grab_glass(void) {
	gbinput_zone_t zones[24];
	int n = build_zones(zones, 24);
	if (!gbinput_start_ex(zones, n, menu_requested, gba_set_touch_keys)) {
		fprintf(stderr, "gbaplay: single-finger fallback (multitouch unavailable)\n");
	}
}

static void media_overlay_update(void) {
	uint32_t now = lv_tick_get();
	uint16_t mask = 0;
	for (int i = 0; i < GBA_HW_COUNT; i++) {
		if (overlay_active[i] && (int32_t)(overlay_until[i] - now) > 0) {
			mask |= gba_hw_action_bit((gba_hw_action_t)i);
		} else {
			overlay_active[i] = false;
		}
	}
	gba_set_key_overlay(mask);
}

static void media_overlay_clear(void) {
	memset(overlay_active, 0, sizeof(overlay_active));
	gba_set_key_overlay(0);
}

bool gbaplay_handle_key(gui_key_t key) {
	if (lv_screen_active() != gbaplay_screen || edit_mode) {
		return false;
	}
	if (menu_layer && !lv_obj_is_hidden(menu_layer)) {
		return false;
	}
	gba_hw_slot_t slot = GBA_HW_SLOT_COUNT;
	if (key == GUI_KEY_PLAY_PAUSE) slot = GBA_HW_SLOT_PLAY;
	else if (key == GUI_KEY_PREV)  slot = GBA_HW_SLOT_PREV;
	else if (key == GUI_KEY_NEXT)  slot = GBA_HW_SLOT_NEXT;
	else return false;

	gba_hw_action_t act = gba_hw_get(slot);
	if (act == GBA_HW_SYSTEM) return false;
	if (act == GBA_HW_MENU) {
		menu_open();
		return true;
	}
	overlay_active[act] = true;
	overlay_until[act] = lv_tick_get() + MEDIA_PULSE_MS;
	media_overlay_update();
	return true;
}

static void fallback_key_cb(lv_event_t *e) {
	if (edit_mode) return;
	uint16_t bit = (uint16_t)(uintptr_t)lv_event_get_user_data(e);
	lv_event_code_t code = lv_event_get_code(e);
	if (code == LV_EVENT_PRESSED) fallback_keys |= bit;
	else fallback_keys &= (uint16_t)~bit;
	if (!gbinput_active()) {
		gba_set_touch_keys(fallback_keys);
	}
}

static void drag_ctrl_cb(lv_event_t *e) {
	if (!edit_mode) return;
	int id = (int)(intptr_t)lv_event_get_user_data(e);
	if (id < 0 || id >= CTRL_COUNT) return;
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;
	lv_point_t v = {0, 0};
	lv_indev_get_vect(indev, &v);
	if (v.x == 0 && v.y == 0) return;
	ctrl_rect_t *r = &cur_layout.ctrl[id];
	r->x = clamp_int(r->x + v.x, 0, panel_w - r->w);
	r->y = clamp_int(r->y + v.y, 0, panel_h - r->h);
	if (ctrl_objs[id]) {
		lv_obj_set_pos(ctrl_objs[id], r->x, r->y);
	}
}

static void add_fallback_zone(lv_obj_t *parent, int x, int y, int w, int h, uint16_t key) {
	lv_obj_t *o = lv_obj_create(parent);
	lv_obj_remove_style_all(o);
	lv_obj_set_pos(o, x, y);
	lv_obj_set_size(o, w, h);
	lv_obj_set_clickable(o, true);
	lv_obj_set_scrollable(o, false);
	lv_obj_add_event_cb(o, fallback_key_cb, LV_EVENT_PRESSED, (void *)(uintptr_t)key);
	lv_obj_add_event_cb(o, fallback_key_cb, LV_EVENT_RELEASED, (void *)(uintptr_t)key);
	lv_obj_add_event_cb(o, fallback_key_cb, LV_EVENT_PRESS_LOST, (void *)(uintptr_t)key);
}

static lv_obj_t *make_ctrl_shell(int id, int radius) {
	const ctrl_rect_t *r = &cur_layout.ctrl[id];
	lv_obj_t *box = lv_obj_create(controls_layer);
	lv_obj_remove_style_all(box);
	lv_obj_set_pos(box, r->x, r->y);
	lv_obj_set_size(box, r->w, r->h);
	lv_obj_set_style_radius(box, radius, 0);
	lv_obj_set_scrollable(box, false);

	lv_opa_t opa = edit_mode ? 210 : opacity_from_idx(cur_layout.opacity_idx);
	lv_obj_set_style_opa(box, opa, 0);

	if (edit_mode) {
		lv_obj_set_style_border_width(box, 2, 0);
		lv_obj_set_style_border_color(box, theme()->accent, 0);
		lv_obj_set_style_border_opa(box, LV_OPA_COVER, 0);
		lv_obj_set_clickable(box, true);
		lv_obj_add_event_cb(box, drag_ctrl_cb, LV_EVENT_PRESSING, (void *)(intptr_t)id);
	} else {
		lv_obj_set_clickable(box, false);
	}

	ctrl_objs[id] = box;
	return box;
}

static void draw_control_label(lv_obj_t *parent, const char *txt) {
	lv_obj_t *lbl = lv_label_create(parent);
	lv_label_set_text(lbl, txt);
	lv_obj_set_style_text_font(lbl, &font_ui_16, 0);
	lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
	lv_obj_center(lbl);
}

static void rebuild_layout(void) {
	load_layout(&cur_layout);
	gba_set_viewport(cur_layout.game_w, cur_layout.game_h, cur_layout.orient);

	// Position game image, pause veil, preview box, and menu zone.
	lv_obj_set_pos(game_image, cur_layout.game_x, cur_layout.game_y);
	lv_obj_set_size(game_image, cur_layout.game_w, cur_layout.game_h);
	lv_obj_set_pos(pause_veil, cur_layout.game_x, cur_layout.game_y);
	lv_obj_set_size(pause_veil, cur_layout.game_w, cur_layout.game_h);
	lv_obj_set_width(veil_label, cur_layout.game_w - 24);
	lv_obj_center(veil_label);

	lv_obj_set_pos(preview_box, cur_layout.game_x, cur_layout.game_y);
	lv_obj_set_size(preview_box, cur_layout.game_w, cur_layout.game_h);
	{
		char ptxt[64];
		if (cur_layout.orient == GBA_ORIENT_PORTRAIT) {
			snprintf(ptxt, sizeof(ptxt), "GBA %dx%d", cur_layout.game_w, cur_layout.game_h);
		} else {
			snprintf(ptxt, sizeof(ptxt), "GBA %dx%d (%s)", cur_layout.game_h, cur_layout.game_w,
					 cur_layout.orient == GBA_ORIENT_LANDSCAPE_90 ? "90" : "270");
		}
		lv_label_set_text(preview_label, ptxt);
		lv_obj_center(preview_label);
	}
	lv_obj_set_hidden(preview_box, !(edit_mode && !gba_running()));

	int mx, my, mw, mh;
	menu_rect(&mx, &my, &mw, &mh);
	lv_obj_set_pos(menu_zone_obj, mx, my);
	lv_obj_set_size(menu_zone_obj, mw, mh);

	// Rebuild visual controls and fallback touch zones.
	lv_obj_clean(controls_layer);
	memset(ctrl_objs, 0, sizeof(ctrl_objs));

	bool show_all = edit_mode;
	lv_color_t pad_col = lv_color_make(58, 58, 64);
	lv_color_t btn_col = lv_color_make(76, 76, 86);

	// D-Pad
	if (show_all || cur_layout.ctrl[CTRL_DPAD].visible) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_DPAD];
		lv_obj_t *box = make_ctrl_shell(CTRL_DPAD, 10);
		int arm = r->w / 3;
		lv_obj_t *v = lv_obj_create(box);
		lv_obj_remove_style_all(v);
		lv_obj_set_size(v, arm, r->h);
		lv_obj_center(v);
		lv_obj_set_style_bg_color(v, pad_col, 0);
		lv_obj_set_style_bg_opa(v, LV_OPA_COVER, 0);
		lv_obj_set_style_radius(v, 8, 0);
		lv_obj_set_clickable(v, false);

		lv_obj_t *h = lv_obj_create(box);
		lv_obj_remove_style_all(h);
		lv_obj_set_size(h, r->w, arm);
		lv_obj_center(h);
		lv_obj_set_style_bg_color(h, pad_col, 0);
		lv_obj_set_style_bg_opa(h, LV_OPA_COVER, 0);
		lv_obj_set_style_radius(h, 8, 0);
		lv_obj_set_clickable(h, false);

		if (!edit_mode) {
			int cw = r->w / 3, ch = r->h / 3;
			for (int row = 0; row < 3; row++) {
				for (int col = 0; col < 3; col++) {
					uint16_t k = dpad_cell_keys(cur_layout.orient, row, col);
					if (!k) continue;
					add_fallback_zone(controls_layer, r->x + col * cw, r->y + row * ch,
									  col == 2 ? (r->w - 2 * cw) : cw, row == 2 ? (r->h - 2 * ch) : ch, k);
				}
			}
		}
	}

	// A, B circles
	for (int id = CTRL_A; id <= CTRL_B; id++) {
		if (!show_all && !cur_layout.ctrl[id].visible) continue;
		const ctrl_rect_t *r = &cur_layout.ctrl[id];
		lv_obj_t *btn = make_ctrl_shell(id, LV_RADIUS_CIRCLE);
		lv_obj_set_style_bg_color(btn, btn_col, 0);
		lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
		draw_control_label(btn, id == CTRL_A ? "A" : "B");
		if (!edit_mode) {
			add_fallback_zone(controls_layer, r->x, r->y, r->w, r->h, id == CTRL_A ? GBA_KEY_A : GBA_KEY_B);
		}
	}

	// L, R pills
	for (int id = CTRL_L; id <= CTRL_R; id++) {
		if (!show_all && !cur_layout.ctrl[id].visible) continue;
		const ctrl_rect_t *r = &cur_layout.ctrl[id];
		lv_obj_t *btn = make_ctrl_shell(id, 10);
		lv_obj_set_style_bg_color(btn, pad_col, 0);
		lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
		draw_control_label(btn, id == CTRL_L ? "L" : "R");
		if (!edit_mode) {
			add_fallback_zone(controls_layer, r->x, r->y, r->w, r->h, id == CTRL_L ? GBA_KEY_L : GBA_KEY_R);
		}
	}

	// Start / Select bar
	if (show_all || cur_layout.ctrl[CTRL_SS].visible) {
		const ctrl_rect_t *r = &cur_layout.ctrl[CTRL_SS];
		lv_obj_t *bar = make_ctrl_shell(CTRL_SS, 8);
		lv_obj_set_style_bg_color(bar, pad_col, 0);
		lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
		draw_control_label(bar, cur_layout.orient == GBA_ORIENT_PORTRAIT ? "SEL  |  STA" : "S/S");
		if (!edit_mode) {
			if (cur_layout.orient == GBA_ORIENT_PORTRAIT) {
				int hw = r->w / 2;
				add_fallback_zone(controls_layer, r->x, r->y, hw, r->h, GBA_KEY_SELECT);
				add_fallback_zone(controls_layer, r->x + hw, r->y, r->w - hw, r->h, GBA_KEY_START);
			} else {
				int hh = r->h / 2;
				uint16_t k0 = (cur_layout.orient == GBA_ORIENT_LANDSCAPE_90) ? GBA_KEY_SELECT : GBA_KEY_START;
				uint16_t k1 = (cur_layout.orient == GBA_ORIENT_LANDSCAPE_90) ? GBA_KEY_START : GBA_KEY_SELECT;
				add_fallback_zone(controls_layer, r->x, r->y, r->w, hh, k0);
				add_fallback_zone(controls_layer, r->x, r->y + hh, r->w, r->h - hh, k1);
			}
		}
	}

	if (menu_pill_btn) {
		int px, py, pw, ph;
		menu_pill_rect(&px, &py, &pw, &ph);
		lv_obj_set_pos(menu_pill_btn, px, py);
		lv_obj_set_size(menu_pill_btn, pw, ph);
		lv_obj_set_hidden(menu_pill_btn, edit_mode);
		if (!edit_mode) {
			lv_obj_move_foreground(menu_pill_btn);
			if (menu_layer && !lv_obj_is_hidden(menu_layer)) {
				lv_obj_move_foreground(menu_layer);
			}
		}
	}

	if (edit_bar) {
		lv_obj_set_hidden(edit_bar, !edit_mode);
		if (edit_mode) lv_obj_move_foreground(edit_bar);
	}
}

static bool menu_still_deaf(void) {
	return lv_tick_elaps(menu_opened_ms) < MENU_DEAF_MS;
}

static void menu_open(void) {
	if (edit_mode || !menu_layer || !lv_obj_is_hidden(menu_layer)) {
		return;
	}
	media_overlay_clear();
	gbinput_stop();
	gba_set_input_capture(false, NULL);
	gba_set_paused(true);
	menu_opened_ms = lv_tick_get();
	if (menu_thumb_img) {
		if (gba_load_state_thumb(menu_thumb_buf, 120, 80)) {
			menu_thumb_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
			menu_thumb_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
			menu_thumb_dsc.header.w = 120;
			menu_thumb_dsc.header.h = 80;
			menu_thumb_dsc.header.stride = 120 * 2;
			menu_thumb_dsc.data_size = sizeof(menu_thumb_buf);
			menu_thumb_dsc.data = (const uint8_t *)menu_thumb_buf;
			lv_image_set_src(menu_thumb_img, &menu_thumb_dsc);
			lv_obj_set_hidden(menu_thumb_img, false);
		} else {
			lv_obj_set_hidden(menu_thumb_img, true);
		}
	}
	lv_obj_set_hidden(menu_layer, false);
	lv_obj_move_foreground(menu_layer);
}

static void menu_close_and_resume(void) {
	if (menu_layer) lv_obj_set_hidden(menu_layer, true);
	gba_set_paused(false);
	grab_glass();
	gba_set_input_capture(true, menu_requested);
}

static void menu_zone_cb(lv_event_t *e) {
	(void)e;
	if (!edit_mode) menu_open();
}

static void menu_resume_cb(lv_event_t *e) {
	(void)e;
	if (!menu_still_deaf()) menu_close_and_resume();
}

static void menu_savestate_cb(lv_event_t *e) {
	(void)e;
	if (menu_still_deaf()) return;
	lv_obj_set_hidden(menu_layer, true);
	waiting_for_state = true;
	gba_request_savestate();
}

static void menu_loadstate_cb(lv_event_t *e) {
	(void)e;
	if (menu_still_deaf()) return;
	lv_obj_set_hidden(menu_layer, true);
	waiting_for_state = true;
	gba_request_loadstate();
}

static void menu_edit_layout_cb(lv_event_t *e) {
	(void)e;
	if (menu_still_deaf()) return;
	lv_obj_set_hidden(menu_layer, true);
	edit_mode = true;
	edit_standalone = false;
	edit_from_menu = true;
	rebuild_layout();
}

static void menu_settings_cb(lv_event_t *e) {
	(void)e;
	if (menu_still_deaf()) return;
	lv_obj_set_hidden(menu_layer, true);
	visiting_settings = true;
	switch_screen(gbasettings_screen);
}

static void menu_reset_cb(lv_event_t *e) {
	(void)e;
	if (menu_still_deaf()) return;
	gba_request_reset();
	menu_close_and_resume();
}

static void menu_quit_cb(lv_event_t *e) {
	(void)e;
	if (menu_still_deaf()) return;
	lv_obj_set_hidden(menu_layer, true);
	back_btn_cb(NULL);
}

static void edit_reset_cb(lv_event_t *e) {
	(void)e;
	reset_ctrl_positions();
	toast_plain(tr("gba_layout_reset_done"));
}

static void edit_save_cb(lv_event_t *e) {
	(void)e;
	save_ctrl_positions();
	toast_plain(tr("gba_layout_saved"));
	edit_mode = false;
	if (edit_standalone) {
		edit_standalone = false;
		edit_from_menu = false;
		back_btn_cb(NULL);
		return;
	}
	edit_from_menu = false;
	rebuild_layout();
	gba_set_paused(false);
	grab_glass();
	gba_set_input_capture(true, menu_requested);
}

static lv_obj_t *make_menu_row(lv_obj_t *parent, const char *tr_key, lv_event_cb_t cb) {
	lv_obj_t *row = lv_btn_create(parent);
	lv_obj_set_size(row, lv_pct(100), 38);
	lv_obj_add_style(row, &theme_style_card, 0);
	lv_obj_add_style(row, &theme_style_card_pressed, LV_STATE_PRESSED);
	lv_obj_set_style_radius(row, 10, 0);
	lv_obj_set_style_border_width(row, 0, 0);
	lv_obj_set_style_shadow_width(row, 0, 0);
	lv_obj_add_event_cb(row, cb, LV_EVENT_CLICKED, NULL);

	lv_obj_t *lbl = lv_label_create(row);
	lv_label_set_text(lbl, tr(tr_key));
	lv_obj_add_style(lbl, &theme_style_text, 0);
	lv_obj_set_style_text_font(lbl, &font_ui_18, 0);
	lv_obj_center(lbl);
	return row;
}

static void build_menu(void) {
	menu_layer = lv_obj_create(gbaplay_screen);
	lv_obj_remove_style_all(menu_layer);
	lv_obj_set_pos(menu_layer, 0, 0);
	lv_obj_set_size(menu_layer, panel_w, panel_h);
	lv_obj_set_style_bg_color(menu_layer, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(menu_layer, LV_OPA_60, 0);
	lv_obj_set_clickable(menu_layer, true);
	lv_obj_set_scrollable(menu_layer, false);
	lv_obj_set_hidden(menu_layer, true);
	lv_obj_add_event_cb(menu_layer, menu_resume_cb, LV_EVENT_CLICKED, NULL);

	lv_obj_t *card = lv_obj_create(menu_layer);
	lv_obj_set_size(card, 236, LV_SIZE_CONTENT);
	lv_obj_center(card);
	lv_obj_add_style(card, &theme_style_screen, 0);
	lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(card, 14, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, 10, 0);
	lv_obj_set_style_pad_gap(card, 5, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	menu_thumb_img = lv_image_create(card);
	lv_obj_set_size(menu_thumb_img, 120, 80);
	lv_obj_set_style_radius(menu_thumb_img, 6, 0);
	lv_obj_set_style_clip_corner(menu_thumb_img, true, 0);
	lv_obj_set_hidden(menu_thumb_img, true);

	make_menu_row(card, "gba_resume", menu_resume_cb);
	make_menu_row(card, "gba_save_state", menu_savestate_cb);
	make_menu_row(card, "gba_load_state", menu_loadstate_cb);
	make_menu_row(card, "gba_edit_buttons", menu_edit_layout_cb);
	make_menu_row(card, "gba_settings", menu_settings_cb);
	make_menu_row(card, "gba_reset_game", menu_reset_cb);
	make_menu_row(card, "gba_quit", menu_quit_cb);
}

static void build_edit_bar(void) {
	edit_bar = lv_obj_create(gbaplay_screen);
	lv_obj_remove_style_all(edit_bar);
	lv_obj_set_pos(edit_bar, 10, 10);
	lv_obj_set_size(edit_bar, panel_w - 20, 44);
	lv_obj_set_style_bg_color(edit_bar, lv_color_make(20, 20, 24), 0);
	lv_obj_set_style_bg_opa(edit_bar, 230, 0);
	lv_obj_set_style_radius(edit_bar, 12, 0);
	lv_obj_set_style_pad_hor(edit_bar, 8, 0);
	lv_obj_set_style_pad_gap(edit_bar, 8, 0);
	lv_obj_set_flex_flow(edit_bar, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(edit_bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_hidden(edit_bar, true);

	lv_obj_t *reset_btn = lv_btn_create(edit_bar);
	lv_obj_set_size(reset_btn, 104, 32);
	lv_obj_set_style_bg_color(reset_btn, theme()->surface_pressed, 0);
	lv_obj_set_style_radius(reset_btn, 8, 0);
	lv_obj_set_style_shadow_width(reset_btn, 0, 0);
	lv_obj_add_event_cb(reset_btn, edit_reset_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *rl = lv_label_create(reset_btn);
	lv_label_set_text(rl, tr("gba_reset_layout"));
	lv_obj_set_style_text_font(rl, &font_ui_16, 0);
	lv_obj_set_style_text_color(rl, theme()->text_primary, 0);
	lv_obj_center(rl);

	lv_obj_t *save_btn = lv_btn_create(edit_bar);
	lv_obj_set_size(save_btn, 104, 32);
	lv_obj_set_style_bg_color(save_btn, theme()->accent, 0);
	lv_obj_set_style_radius(save_btn, 8, 0);
	lv_obj_set_style_shadow_width(save_btn, 0, 0);
	lv_obj_add_event_cb(save_btn, edit_save_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *sl = lv_label_create(save_btn);
	lv_label_set_text(sl, tr("gba_save_layout"));
	lv_obj_set_style_text_font(sl, &font_ui_16, 0);
	lv_obj_set_style_text_color(sl, theme_on_accent(), 0);
	lv_obj_center(sl);
}

static void poll_cb(lv_timer_t *timer) {
	(void)timer;
	if (edit_mode) {
		return;
	}
	media_overlay_update();

	if (waiting_for_state) {
		int res = gba_take_state_result();
		if (res != 0) {
			waiting_for_state = false;
			if (res == 1) toast_plain(tr("gba_state_saved"));
			else if (res == -1) toast_plain(tr("gba_state_save_failed"));
			else if (res == 2) toast_plain(tr("gba_state_loaded"));
			else if (res == -2) toast_plain(tr("gba_state_load_failed"));
			gba_set_paused(false);
			grab_glass();
			gba_set_input_capture(true, menu_requested);
		}
		return;
	}

	if (gba_failed()) {
		lv_label_set_text(veil_label, tr("gba_load_failed"));
		lv_obj_set_hidden(pause_veil, false);
		lv_obj_set_hidden(game_image, true);
		return;
	}

	uint32_t frames = gba_frame_count();
	if (!gba_running() || frames == 0 || frames == last_frame) {
		return;
	}
	if (!gba_present()) {
		return;
	}
	const uint16_t *pixels = gba_screen();
	if (!pixels) {
		return;
	}
	last_frame = frames;

	game_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
	game_dsc.header.w = (uint32_t)gba_frame_w();
	game_dsc.header.h = (uint32_t)gba_frame_h();
	game_dsc.header.stride = game_dsc.header.w * 2;
	game_dsc.data_size = game_dsc.header.stride * game_dsc.header.h;
	game_dsc.data = (const uint8_t *)pixels;

	lv_image_set_src(game_image, &game_dsc);
	lv_obj_invalidate(game_image);
	lv_obj_set_hidden(game_image, false);
	lv_obj_set_hidden(pause_veil, true);
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	topbar_set_hidden(true);
	back_btn_force_hidden(true);
	volume_overlay_allow_outside_player(true);
	media_overlay_clear();
	fallback_keys = 0;

	rebuild_layout();

	if (edit_mode) {
		lv_obj_set_hidden(pause_veil, true);
		lv_obj_set_hidden(game_image, !gba_running());
		gbinput_stop();
		gba_set_input_capture(false, NULL);
		return;
	}

	if (pending_rom[0]) {
		gba_start(pending_rom, pending_title);
		pending_rom[0] = '\0';
	}

	if (visiting_settings) {
		visiting_settings = false;
		gba_refresh_settings();
		if (gba_running() && gba_paused()) {
			gba_set_paused(false);
		}
	}

	grab_glass();
	gba_set_input_capture(true, menu_requested);

	last_frame = 0;
	lv_label_set_text(veil_label, tr("gba_starting"));
	lv_obj_set_hidden(pause_veil, false);
	lv_obj_set_hidden(game_image, true);
	lv_obj_set_hidden(preview_box, true);

	lv_timer_resume(poll_timer);
	lv_timer_ready(poll_timer);
	refresh_period_set(GAME_REFRESH_MS);
}

static void screen_unloaded_cb(lv_event_t *e) {
	(void)e;
	lv_timer_pause(poll_timer);

	if (menu_layer) lv_obj_set_hidden(menu_layer, true);
	if (edit_bar) lv_obj_set_hidden(edit_bar, true);
	waiting_for_state = false;

	media_overlay_clear();
	gbinput_stop();
	gba_set_input_capture(false, NULL);
	fallback_keys = 0;

	lv_image_set_src(game_image, NULL);
	game_dsc.data = NULL;

	if (!visiting_settings && !edit_standalone) {
		gba_stop();
	}
	edit_mode = false;
	edit_standalone = false;
	edit_from_menu = false;

	refresh_period_restore();
	volume_overlay_allow_outside_player(false);
	back_btn_force_hidden(false);
	topbar_set_hidden(false);
}

void gbaplay_open(const char *rom_path, const char *title) {
	if (!rom_path || !rom_path[0]) return;
	edit_mode = false;
	edit_standalone = false;
	snprintf(pending_rom, sizeof(pending_rom), "%s", rom_path);
	snprintf(pending_title, sizeof(pending_title), "%s", title ? title : "");
	switch_screen(gbaplay_screen);
}

void gbaplay_open_layout_editor(void) {
	edit_mode = true;
	edit_standalone = !gba_running();
	edit_from_menu = false;
	pending_rom[0] = '\0';
	if (lv_screen_active() == gbaplay_screen) {
		gbinput_stop();
		gba_set_input_capture(false, NULL);
		rebuild_layout();
	} else {
		switch_screen(gbaplay_screen);
	}
}

void gbaplay_init(gui_config_t *cfg) {
	panel_w = (int)cfg->screen_width;
	panel_h = (int)cfg->screen_height;

	lv_display_t *disp = lv_display_get_default();
	int glass_w = disp ? (int)lv_display_get_horizontal_resolution(disp) : panel_w;
	int glass_h = disp ? (int)lv_display_get_vertical_resolution(disp) : panel_h;
	gbinput_set_glass(glass_w, glass_h);

	lv_obj_add_style(gbaplay_screen, &theme_style_screen, 0);
	lv_obj_set_style_bg_color(gbaplay_screen, lv_color_black(), 0);
	lv_obj_set_scrollable(gbaplay_screen, false);

	// Preview rectangle shown when editing layout without a running game.
	preview_box = lv_obj_create(gbaplay_screen);
	lv_obj_remove_style_all(preview_box);
	lv_obj_set_style_bg_color(preview_box, lv_color_make(22, 26, 36), 0);
	lv_obj_set_style_bg_opa(preview_box, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(preview_box, 2, 0);
	lv_obj_set_style_border_color(preview_box, theme()->accent, 0);
	lv_obj_set_hidden(preview_box, true);

	preview_label = lv_label_create(preview_box);
	lv_label_set_text(preview_label, "GBA");
	lv_obj_set_style_text_font(preview_label, &font_ui_20, 0);
	lv_obj_set_style_text_color(preview_label, lv_color_make(190, 200, 220), 0);
	lv_obj_center(preview_label);

	pause_veil = lv_obj_create(gbaplay_screen);
	lv_obj_remove_style_all(pause_veil);
	lv_obj_set_style_bg_color(pause_veil, lv_color_make(20, 20, 24), 0);
	lv_obj_set_style_bg_opa(pause_veil, LV_OPA_COVER, 0);
	veil_label = lv_label_create(pause_veil);
	lv_label_set_text(veil_label, tr("gba_starting"));
	lv_label_set_long_mode(veil_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_style_text_align(veil_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(veil_label, &font_ui_18, 0);
	lv_obj_set_style_text_color(veil_label, lv_color_make(160, 160, 170), 0);
	lv_obj_center(veil_label);

	game_image = lv_image_create(gbaplay_screen);
	lv_obj_set_hidden(game_image, true);

	menu_zone_obj = lv_obj_create(gbaplay_screen);
	lv_obj_remove_style_all(menu_zone_obj);
	lv_obj_set_clickable(menu_zone_obj, true);
	lv_obj_set_scrollable(menu_zone_obj, false);
	lv_obj_add_event_cb(menu_zone_obj, menu_zone_cb, LV_EVENT_CLICKED, NULL);

	controls_layer = lv_obj_create(gbaplay_screen);
	lv_obj_remove_style_all(controls_layer);
	lv_obj_set_pos(controls_layer, 0, 0);
	lv_obj_set_size(controls_layer, panel_w, panel_h);
	lv_obj_set_clickable(controls_layer, false);
	lv_obj_set_scrollable(controls_layer, false);

	menu_pill_btn = lv_btn_create(gbaplay_screen);
	lv_obj_remove_style_all(menu_pill_btn);
	lv_obj_set_style_radius(menu_pill_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(menu_pill_btn, lv_color_make(28, 30, 38), 0);
	lv_obj_set_style_bg_opa(menu_pill_btn, 185, 0);
	lv_obj_set_style_border_width(menu_pill_btn, 1, 0);
	lv_obj_set_style_border_color(menu_pill_btn, lv_color_white(), 0);
	lv_obj_set_style_border_opa(menu_pill_btn, LV_OPA_30, 0);
	lv_obj_set_clickable(menu_pill_btn, true);
	lv_obj_set_scrollable(menu_pill_btn, false);
	lv_obj_add_event_cb(menu_pill_btn, menu_zone_cb, LV_EVENT_CLICKED, NULL);
	{
		lv_obj_t *ml = lv_label_create(menu_pill_btn);
		lv_label_set_text(ml, "<  MENU");
		lv_obj_set_style_text_font(ml, &font_ui_14, 0);
		lv_obj_set_style_text_color(ml, lv_color_white(), 0);
		lv_obj_center(ml);
	}

	build_menu();
	build_edit_bar();
	rebuild_layout();

	poll_timer = lv_timer_create(poll_cb, POLL_MS, NULL);
	lv_timer_pause(poll_timer);

	lv_obj_add_event_cb(gbaplay_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(gbaplay_screen, screen_unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
}
