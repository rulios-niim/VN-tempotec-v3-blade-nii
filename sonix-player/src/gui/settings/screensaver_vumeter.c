#include "screensaver_vumeter.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "src/gui/fonts/fonts.h"
#include "src/system/audio/visualizer.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static lv_obj_t *vu_canvas;
static float needle_l;
static float needle_r;
static float peak_l;
static float peak_r;

static void draw_single_meter(lv_layer_t *layer, int x0, int y0, int mw, int mh,
							  float level, float peak, const char *ch_label) {
	// Outer gunmetal bezel
	lv_draw_rect_dsc_t rect;
	lv_draw_rect_dsc_init(&rect);
	rect.bg_color = lv_color_hex(0x181B22);
	rect.bg_opa = LV_OPA_COVER;
	rect.border_color = lv_color_hex(0x3B414E);
	rect.border_width = 2;
	rect.radius = 12;
	lv_area_t outer = {x0, y0, x0 + mw, y0 + mh};
	lv_draw_rect(layer, &rect, &outer);

	// Warm amber backlit dial face
	int pad = 8;
	lv_draw_rect_dsc_init(&rect);
	rect.bg_color = lv_color_hex(0x2B1E0D);
	rect.bg_grad.dir = LV_GRAD_DIR_VER;
	rect.bg_grad.stops_count = 2;
	rect.bg_grad.stops[0].color = lv_color_hex(0x3E2B12);
	rect.bg_grad.stops[0].frac = 0;
	rect.bg_grad.stops[1].color = lv_color_hex(0x1E1509);
	rect.bg_grad.stops[1].frac = 255;
	rect.bg_opa = LV_OPA_COVER;
	rect.radius = 8;
	rect.border_width = 1;
	rect.border_color = lv_color_hex(0x6C5128);
	lv_area_t dial = {x0 + pad, y0 + pad, x0 + mw - pad, y0 + mh - pad};
	lv_draw_rect(layer, &rect, &dial);

	// Pivot below the bottom of the dial so needle sweeps gracefully
	float cx = (float)(dial.x1 + dial.x2) * 0.5f;
	float cy = (float)dial.y2 + (float)mh * 0.24f;
	float radius = (float)(dial.y2 - dial.y1) * 1.02f;

	// Scale arc ticks from -42 deg (left) to +42 deg (right)
	static const float TICK_FRACS[9] = {0.0f, 0.14f, 0.28f, 0.42f, 0.55f, 0.66f, 0.76f, 0.87f, 1.0f};
	lv_draw_line_dsc_t ln;
	lv_draw_line_dsc_init(&ln);
	for (int i = 0; i < 9; i++) {
		float deg = -42.0f + TICK_FRACS[i] * 84.0f;
		float rad = deg * (float)(M_PI / 180.0);
		float s = sinf(rad), c = cosf(rad);
		bool red_zone = (TICK_FRACS[i] >= 0.75f);
		float r_in = radius * (i % 2 == 0 ? 0.80f : 0.86f);
		float r_out = radius * 0.96f;
		ln.color = red_zone ? lv_color_hex(0xE84D3D) : lv_color_hex(0xF1D59B);
		ln.width = (i % 2 == 0) ? 2 : 1;
		ln.opa = LV_OPA_COVER;
		ln.p1.x = cx + s * r_in;
		ln.p1.y = cy - c * r_in;
		ln.p2.x = cx + s * r_out;
		ln.p2.y = cy - c * r_out;
		lv_draw_line(layer, &ln);
	}

	// Connecting arc segments (cream + red overload zone)
	for (int s = 0; s < 24; s++) {
		float f0 = (float)s / 24.0f;
		float f1 = (float)(s + 1) / 24.0f;
		float a0 = (-42.0f + f0 * 84.0f) * (float)(M_PI / 180.0);
		float a1 = (-42.0f + f1 * 84.0f) * (float)(M_PI / 180.0);
		float ra = radius * 0.88f;
		ln.color = (f0 >= 0.72f) ? lv_color_hex(0xE84D3D) : lv_color_hex(0xE8C882);
		ln.width = (f0 >= 0.72f) ? 4 : 2;
		ln.p1.x = cx + sinf(a0) * ra;
		ln.p1.y = cy - cosf(a0) * ra;
		ln.p2.x = cx + sinf(a1) * ra;
		ln.p2.y = cy - cosf(a1) * ra;
		lv_draw_line(layer, &ln);
	}

	// Needle shadow & amber-white pointer
	if (level < 0.0f) level = 0.0f;
	if (level > 1.0f) level = 1.0f;
	float ndeg = -42.0f + level * 84.0f;
	float nrad = ndeg * (float)(M_PI / 180.0);
	float nx = cx + sinf(nrad) * (radius * 0.94f);
	float ny = cy - cosf(nrad) * (radius * 0.94f);

	ln.color = lv_color_hex(0x100A04);
	ln.width = 4;
	ln.opa = LV_OPA_50;
	ln.p1.x = cx + 2;
	ln.p1.y = cy + 1;
	ln.p2.x = nx + 2;
	ln.p2.y = ny + 1;
	lv_draw_line(layer, &ln);

	ln.color = lv_color_hex(0xFF9C42);
	ln.width = 2;
	ln.opa = LV_OPA_COVER;
	ln.p1.x = cx;
	ln.p1.y = cy;
	ln.p2.x = nx;
	ln.p2.y = ny;
	lv_draw_line(layer, &ln);

	// Pivot cap
	lv_draw_rect_dsc_init(&rect);
	rect.bg_color = lv_color_hex(0x12141A);
	rect.border_color = lv_color_hex(0x705832);
	rect.border_width = 2;
	rect.radius = LV_RADIUS_CIRCLE;
	int cap_r = 16;
	lv_area_t cap = {(int32_t)cx - cap_r, dial.y2 - cap_r + 6, (int32_t)cx + cap_r, dial.y2 + cap_r + 6};
	lv_draw_rect(layer, &rect, &cap);

	// Peak LED dot (top-right inside dial)
	bool hot = (peak > 0.80f);
	lv_draw_rect_dsc_init(&rect);
	rect.bg_color = hot ? lv_color_hex(0xFF3333) : lv_color_hex(0x451616);
	rect.bg_opa = LV_OPA_COVER;
	rect.radius = LV_RADIUS_CIRCLE;
	lv_area_t led = {dial.x2 - 18, dial.y1 + 8, dial.x2 - 8, dial.y1 + 18};
	lv_draw_rect(layer, &rect, &led);

	// Labels: channel + VU + dB markings
	lv_draw_label_dsc_t lbl;
	lv_draw_label_dsc_init(&lbl);
	lbl.font = &font_ui_14;
	lbl.color = lv_color_hex(0xE8C882);
	lbl.text = ch_label;
	lv_area_t la = {dial.x1 + 10, dial.y1 + 6, dial.x1 + 40, dial.y1 + 26};
	lv_draw_label(layer, &lbl, &la);

	lbl.text = "VU";
	lbl.color = lv_color_hex(0xC9A66B);
	lbl.align = LV_TEXT_ALIGN_CENTER;
	lv_area_t va = {(int32_t)cx - 24, dial.y2 - 34, (int32_t)cx + 24, dial.y2 - 14};
	lv_draw_label(layer, &lbl, &va);
}

static void vu_draw_cb(lv_event_t *e) {
	lv_obj_t *obj = lv_event_get_target_obj(e);
	lv_layer_t *layer = lv_event_get_layer(e);
	lv_area_t a;
	lv_obj_get_coords(obj, &a);
	int w = lv_area_get_width(&a);
	int h = lv_area_get_height(&a);
	if (w < 40 || h < 40) return;

	// Background panel
	lv_draw_rect_dsc_t bg;
	lv_draw_rect_dsc_init(&bg);
	bg.bg_color = lv_color_hex(0x0B0D11);
	bg.bg_opa = LV_OPA_COVER;
	lv_draw_rect(layer, &bg, &a);

	int gap = 10;
	int mx = a.x1 + 12;
	int mw = w - 24;
	int mh = (h - gap - 16) / 2;
	if (mh > 130) mh = 130;
	int total_h = mh * 2 + gap;
	int my0 = a.y1 + (h - total_h) / 2;

	draw_single_meter(layer, mx, my0, mw, mh, needle_l, peak_l, "L");
	draw_single_meter(layer, mx, my0 + mh + gap, mw, mh, needle_r, peak_r, "R");
}

void vumeter_draw(lv_obj_t *parent, int w, int h) {
	if (!vu_canvas) {
		vu_canvas = lv_obj_create(parent);
		lv_obj_remove_style_all(vu_canvas);
		lv_obj_set_scrollable(vu_canvas, false);
		lv_obj_set_clickable(vu_canvas, false);
		lv_obj_add_event_cb(vu_canvas, vu_draw_cb, LV_EVENT_DRAW_MAIN, NULL);
	}
	lv_obj_set_pos(vu_canvas, 0, 0);
	lv_obj_set_size(vu_canvas, w, h);
	lv_obj_set_hidden(vu_canvas, false);

	uint8_t bands[VISUALIZER_BANDS] = {0};
	visualizer_levels(bands);
	float energy = (float)visualizer_energy_level() / 255.0f;
	float low = ((float)bands[0] + (float)bands[1] + (float)bands[2] + (float)bands[3]) / (4.0f * 255.0f);
	float hi = ((float)bands[2] + (float)bands[3] + (float)bands[4] + (float)bands[5]) / (4.0f * 255.0f);

	float tgt_l = energy * 0.55f + low * 0.55f;
	float tgt_r = energy * 0.55f + hi * 0.55f;
	if (tgt_l > 1.0f) tgt_l = 1.0f;
	if (tgt_r > 1.0f) tgt_r = 1.0f;

	// Classic VU ballistics: snappy rise, smooth weighted fallback
	needle_l += (tgt_l - needle_l) * (tgt_l > needle_l ? 0.36f : 0.14f);
	needle_r += (tgt_r - needle_r) * (tgt_r > needle_r ? 0.36f : 0.14f);
	if (needle_l > peak_l) peak_l = needle_l; else peak_l *= 0.94f;
	if (needle_r > peak_r) peak_r = needle_r; else peak_r *= 0.94f;

	lv_obj_invalidate(vu_canvas);
}

void vumeter_release(void) {
	if (vu_canvas) {
		lv_obj_delete(vu_canvas);
		vu_canvas = NULL;
	}
	needle_l = needle_r = peak_l = peak_r = 0.0f;
}
