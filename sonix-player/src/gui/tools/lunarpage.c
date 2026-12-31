#include "lunarpage.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/lang.h"
#include "src/system/tools/lunar.h"

lv_obj_t *lunarpage_screen;

static int panel_w = 320, panel_h = 480;
static int view_month = 1, view_year = 2027;
static int sel_day = 1, sel_mon = 1, sel_year = 2027;
static int today_day = 1, today_mon = 1, today_year = 2027;

static lv_obj_t *title_lbl;
static lv_obj_t *month_lbl;
static lv_obj_t *today_btn;
static lv_obj_t *today_lbl;
static lv_obj_t *wday_lbls[7];
static lv_obj_t *grid_box;
static lv_obj_t *cells[42];
static lv_obj_t *cell_solar[42];
static lv_obj_t *cell_lunar[42];
static int cell_d[42], cell_m[42], cell_y[42];

static lv_obj_t *detail_card;
static lv_obj_t *detail_solar;
static lv_obj_t *detail_lunar;
static lv_obj_t *detail_canchi;
static lv_obj_t *detail_hol_pill;
static lv_obj_t *detail_hol_lbl;

static lv_point_t swipe_start;
static bool swipe_tracking;
static bool swipe_consumed;

static const char *const WDAY_KEYS[7] = {
	"lunar_mon", "lunar_tue", "lunar_wed", "lunar_thu",
	"lunar_fri", "lunar_sat", "lunar_sun",
};

static void read_today(void) {
	time_t now = time(NULL);
	struct tm lt;
	localtime_r(&now, &lt);
	today_day = lt.tm_mday;
	today_mon = lt.tm_mon + 1;
	today_year = lt.tm_year + 1900;
}

static void refresh_detail(void) {
	if (!detail_solar || !detail_lunar || !detail_canchi) return;
	lunar_date_t ld;
	lunar_from_solar(sel_day, sel_mon, sel_year, &ld);

	char sbuf[64], lbuf[96], ccy[32], ccm[32], ccd[32], ccbuf[128];
	snprintf(sbuf, sizeof(sbuf), "%s: %02d/%02d/%04d", tr("lunar_solar_label"), sel_day, sel_mon, sel_year);
	lv_label_set_text(detail_solar, sbuf);

	snprintf(lbuf, sizeof(lbuf), "%s: %02d/%02d/%04d%s%s",
			 tr("lunar_lunar_label"), ld.day, ld.month, ld.year,
			 ld.leap ? " (" : "", ld.leap ? tr("lunar_leap") : "");
	if (ld.leap) {
		size_t len = strlen(lbuf);
		if (len + 2 < sizeof(lbuf)) {
			lbuf[len] = ')';
			lbuf[len + 1] = '\0';
		}
	}
	lv_label_set_text(detail_lunar, lbuf);

	lunar_can_chi_year(ld.year, ccy, sizeof(ccy));
	lunar_can_chi_month(ld.year, ld.month, ccm, sizeof(ccm));
	lunar_can_chi_day(ld.jd, ccd, sizeof(ccd));
	snprintf(ccbuf, sizeof(ccbuf), "%s %s \xC2\xB7 %s %s",
			 tr("lunar_year_prefix"), ccy, tr("lunar_day_prefix"), ccd);
	lv_label_set_text(detail_canchi, ccbuf);

	const char *hol_key = NULL;
	lunar_holiday_kind_t hk = lunar_holiday_key(sel_day, sel_mon, &ld, &hol_key);
	if (detail_hol_pill && detail_hol_lbl) {
		if (hk != LUNAR_HOL_NONE && hol_key) {
			lv_label_set_text(detail_hol_lbl, tr(hol_key));
			if (hk == LUNAR_HOL_TET) {
				lv_obj_set_style_bg_color(detail_hol_pill, lv_color_hex(0x991B1B), 0);
				lv_obj_set_style_bg_opa(detail_hol_pill, LV_OPA_COVER, 0);
				lv_obj_set_style_border_color(detail_hol_pill, lv_color_hex(0xF59E0B), 0);
				lv_obj_set_style_border_width(detail_hol_pill, 1, 0);
				lv_obj_set_style_text_color(detail_hol_lbl, lv_color_hex(0xFFD700), 0);
			} else if (hk == LUNAR_HOL_LUNAR) {
				lv_obj_set_style_bg_color(detail_hol_pill, lv_color_hex(0x92400E), 0);
				lv_obj_set_style_bg_opa(detail_hol_pill, LV_OPA_80, 0);
				lv_obj_set_style_border_width(detail_hol_pill, 0, 0);
				lv_obj_set_style_text_color(detail_hol_lbl, lv_color_hex(0xFDE68A), 0);
			} else {
				lv_obj_set_style_bg_color(detail_hol_pill, lv_color_hex(0x0369A1), 0);
				lv_obj_set_style_bg_opa(detail_hol_pill, LV_OPA_80, 0);
				lv_obj_set_style_border_width(detail_hol_pill, 0, 0);
				lv_obj_set_style_text_color(detail_hol_lbl, lv_color_white(), 0);
			}
			lv_obj_set_hidden(detail_hol_pill, false);
		} else {
			lv_obj_set_hidden(detail_hol_pill, true);
		}
	}
	if (detail_card) {
		lv_obj_set_style_bg_color(detail_card, theme()->panel, 0);
		lv_obj_set_style_border_color(detail_card, theme()->accent, 0);
	}
	lv_obj_set_style_text_color(detail_solar, theme()->text_primary, 0);
	lv_obj_set_style_text_color(detail_lunar, theme()->accent, 0);
	lv_obj_set_style_text_color(detail_canchi, theme()->text_secondary, 0);
}

static void refresh_grid(void) {
	if (!month_lbl) return;
	if (title_lbl) lv_label_set_text(title_lbl, tr("lunar_calendar"));
	if (today_lbl) lv_label_set_text(today_lbl, tr("lunar_today"));
	if (today_btn) {
		lv_obj_set_style_bg_color(today_btn, theme()->accent, 0);
		lv_obj_set_style_text_color(today_lbl, theme_on_accent(), 0);
	}
	for (int i = 0; i < 7; i++) {
		if (wday_lbls[i]) {
			lv_label_set_text(wday_lbls[i], tr(WDAY_KEYS[i]));
			lv_obj_set_style_text_color(wday_lbls[i],
										i == 6 ? lv_color_hex(0xEF4444) : theme()->text_secondary, 0);
		}
	}

	char mbuf[48];
	snprintf(mbuf, sizeof(mbuf), tr("lunar_month_fmt"), view_month, view_year);
	lv_label_set_text(month_lbl, mbuf);
	lv_obj_set_style_text_color(month_lbl, theme()->text_primary, 0);

	int first_w = lunar_solar_weekday_mon0(1, view_month, view_year); // 0=Mon..6=Sun
	int days_cur = lunar_solar_days_in_month(view_month, view_year);
	int prev_m = (view_month == 1) ? 12 : view_month - 1;
	int prev_y = (view_month == 1) ? view_year - 1 : view_year;
	int days_prev = lunar_solar_days_in_month(prev_m, prev_y);
	int next_m = (view_month == 12) ? 1 : view_month + 1;
	int next_y = (view_month == 12) ? view_year + 1 : view_year;

	for (int i = 0; i < 42; i++) {
		int d, m, y;
		bool in_cur = true;
		if (i < first_w) {
			d = days_prev - first_w + 1 + i;
			m = prev_m;
			y = prev_y;
			in_cur = false;
		} else if (i < first_w + days_cur) {
			d = i - first_w + 1;
			m = view_month;
			y = view_year;
		} else {
			d = i - (first_w + days_cur) + 1;
			m = next_m;
			y = next_y;
			in_cur = false;
		}
		cell_d[i] = d;
		cell_m[i] = m;
		cell_y[i] = y;

		lunar_date_t ld;
		lunar_from_solar(d, m, y, &ld);
		const char *hol_key = NULL;
		lunar_holiday_kind_t hk = lunar_holiday_key(d, m, &ld, &hol_key);

		bool is_today = (d == today_day && m == today_mon && y == today_year);
		bool is_sel = (d == sel_day && m == sel_mon && y == sel_year);
		bool is_sun = (i % 7 == 6);

		char sb[8], lb[12];
		snprintf(sb, sizeof(sb), "%d", d);
		if (ld.day == 1) {
			snprintf(lb, sizeof(lb), "%d/%d", ld.day, ld.month);
		} else {
			snprintf(lb, sizeof(lb), "%d", ld.day);
		}
		lv_label_set_text(cell_solar[i], sb);
		lv_label_set_text(cell_lunar[i], lb);

		lv_color_t bg = theme()->panel;
		lv_opa_t bg_opa = in_cur ? LV_OPA_50 : LV_OPA_20;
		lv_color_t bd = theme()->text_secondary;
		lv_opa_t bd_opa = LV_OPA_10;
		int bd_w = 0;
		lv_color_t s_col = is_sun ? lv_color_hex(0xF87171) : theme()->text_primary;
		lv_color_t l_col = (ld.day == 1 || ld.day == 15) ? theme()->accent : theme()->text_secondary;
		lv_opa_t txt_opa = in_cur ? LV_OPA_COVER : LV_OPA_40;

		if (hk == LUNAR_HOL_TET) {
			// Giao thừa (29/30 Tết) -> Mùng 3 Tết: crimson red bg + gold text!
			bg = lv_color_hex(0x991B1B);
			bg_opa = in_cur ? LV_OPA_80 : LV_OPA_50;
			bd = lv_color_hex(0xF59E0B);
			bd_opa = LV_OPA_COVER;
			bd_w = 1;
			s_col = lv_color_hex(0xFFD700);
			l_col = lv_color_hex(0xFFE066);
			txt_opa = in_cur ? LV_OPA_COVER : LV_OPA_70;
		} else if (hk == LUNAR_HOL_LUNAR) {
			bg = lv_color_hex(0x92400E);
			bg_opa = in_cur ? LV_OPA_50 : LV_OPA_30;
			bd = lv_color_hex(0xF59E0B);
			bd_opa = LV_OPA_50;
			bd_w = 1;
			l_col = lv_color_hex(0xFDE68A);
		} else if (hk == LUNAR_HOL_SOLAR) {
			bg = lv_color_hex(0x0369A1);
			bg_opa = in_cur ? LV_OPA_50 : LV_OPA_30;
			bd = lv_color_hex(0x38BDF8);
			bd_opa = LV_OPA_50;
			bd_w = 1;
			l_col = lv_color_hex(0xBAE6FD);
		}

		if (is_today) {
			bd = theme()->accent;
			bd_opa = LV_OPA_COVER;
			bd_w = 2;
		}
		if (is_sel) {
			bd = (hk == LUNAR_HOL_TET) ? lv_color_hex(0xFFD700) : lv_color_white();
			bd_opa = LV_OPA_COVER;
			bd_w = 2;
			if (hk != LUNAR_HOL_TET) {
				bg = lv_color_mix(theme()->accent, bg, 90);
				bg_opa = LV_OPA_80;
			}
		}

		lv_obj_set_style_bg_color(cells[i], bg, 0);
		lv_obj_set_style_bg_opa(cells[i], bg_opa, 0);
		lv_obj_set_style_border_color(cells[i], bd, 0);
		lv_obj_set_style_border_opa(cells[i], bd_opa, 0);
		lv_obj_set_style_border_width(cells[i], bd_w, 0);
		lv_obj_set_style_text_color(cell_solar[i], s_col, 0);
		lv_obj_set_style_text_opa(cell_solar[i], txt_opa, 0);
		lv_obj_set_style_text_color(cell_lunar[i], l_col, 0);
		lv_obj_set_style_text_opa(cell_lunar[i], txt_opa, 0);
	}
	refresh_detail();
}

static void step_month(int delta) {
	view_month += delta;
	if (view_month < 1) {
		view_month = 12;
		view_year--;
	} else if (view_month > 12) {
		view_month = 1;
		view_year++;
	}
	if (view_year < 1901) view_year = 1901;
	if (view_year > 2099) view_year = 2099;
	sel_mon = view_month;
	sel_year = view_year;
	int max_d = lunar_solar_days_in_month(sel_mon, sel_year);
	if (sel_day > max_d) sel_day = max_d;
	refresh_grid();
}

static void prev_month_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	step_month(-1);
}

static void next_month_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	step_month(1);
}

static void today_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	read_today();
	view_month = sel_mon = today_mon;
	view_year = sel_year = today_year;
	sel_day = today_day;
	refresh_grid();
}

static void cell_click_cb(lv_event_t *e) {
	if (switcher_back_drag_active() || swipe_consumed) {
		swipe_consumed = false;
		return;
	}
	int i = (int)(intptr_t)lv_event_get_user_data(e);
	if (i < 0 || i >= 42) return;
	sel_day = cell_d[i];
	sel_mon = cell_m[i];
	sel_year = cell_y[i];
	if (sel_mon != view_month || sel_year != view_year) {
		view_month = sel_mon;
		view_year = sel_year;
	}
	refresh_grid();
}

static void grid_swipe_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;
	if (code == LV_EVENT_PRESSED) {
		lv_indev_get_point(indev, &swipe_start);
		swipe_tracking = true;
		swipe_consumed = false;
	} else if (code == LV_EVENT_RELEASED && swipe_tracking) {
		swipe_tracking = false;
		lv_point_t pt;
		lv_indev_get_point(indev, &pt);
		int dx = pt.x - swipe_start.x;
		int dy = pt.y - swipe_start.y;
		if (LV_ABS(dx) > 48 && LV_ABS(dx) > LV_ABS(dy) * 2) {
			swipe_consumed = true;
			step_month(dx < 0 ? 1 : -1);
		}
	} else if (code == LV_EVENT_PRESS_LOST) {
		swipe_tracking = false;
	}
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	read_today();
	refresh_grid();
}

static void theme_refresh_cb(void) {
	if (lunarpage_screen) {
		lv_obj_set_style_bg_color(lunarpage_screen, theme()->screen_bg, 0);
		refresh_grid();
	}
}

void lunarpage_init(gui_config_t *cfg) {
	panel_w = (int)cfg->screen_width;
	panel_h = (int)cfg->screen_height;
	read_today();
	view_month = sel_mon = today_mon;
	view_year = sel_year = today_year;
	sel_day = today_day;

	lv_obj_set_style_bg_color(lunarpage_screen, theme()->screen_bg, 0);
	lv_obj_set_style_bg_opa(lunarpage_screen, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(lunarpage_screen, false);

	title_lbl = settingsrow_title(lunarpage_screen, cfg, "lunar_calendar");
	settingsrow_title_corner_slots(title_lbl, cfg, 1);

	today_btn = lv_btn_create(lunarpage_screen);
	lv_obj_set_size(today_btn, LV_SIZE_CONTENT, 30);
	lv_obj_set_style_radius(today_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_hor(today_btn, 10, 0);
	lv_obj_set_style_border_width(today_btn, 0, 0);
	lv_obj_set_style_shadow_width(today_btn, 0, 0);
	lv_obj_set_style_bg_color(today_btn, theme()->accent, 0);
	lv_obj_align(today_btn, LV_ALIGN_TOP_RIGHT, -10, (int)cfg->top_bar_height + 6);
	lv_obj_add_event_cb(today_btn, today_cb, LV_EVENT_CLICKED, NULL);
	today_lbl = lv_label_create(today_btn);
	lv_obj_set_style_text_font(today_lbl, &font_ui_14, 0);
	lv_obj_center(today_lbl);

	int top = settingsrow_content_top(cfg);
	int pad_h = 8;
	int inner_w = panel_w - pad_h * 2;

	// Month navigator
	lv_obj_t *nav = lv_obj_create(lunarpage_screen);
	lv_obj_remove_style_all(nav);
	lv_obj_set_pos(nav, pad_h, top);
	lv_obj_set_size(nav, inner_w, 34);
	lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(nav, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *prev_b = lv_btn_create(nav);
	lv_obj_set_size(prev_b, 38, 30);
	lv_obj_set_style_radius(prev_b, 8, 0);
	lv_obj_set_style_bg_color(prev_b, theme()->panel, 0);
	lv_obj_set_style_shadow_width(prev_b, 0, 0);
	lv_obj_set_style_border_width(prev_b, 0, 0);
	lv_obj_add_event_cb(prev_b, prev_month_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *pl = lv_label_create(prev_b);
	lv_label_set_text(pl, "<");
	lv_obj_set_style_text_font(pl, &font_ui_18, 0);
	lv_obj_center(pl);

	month_lbl = lv_label_create(nav);
	lv_obj_set_style_text_font(month_lbl, &font_ui_18, 0);
	lv_label_set_text(month_lbl, "01 / 2027");

	lv_obj_t *next_b = lv_btn_create(nav);
	lv_obj_set_size(next_b, 38, 30);
	lv_obj_set_style_radius(next_b, 8, 0);
	lv_obj_set_style_bg_color(next_b, theme()->panel, 0);
	lv_obj_set_style_shadow_width(next_b, 0, 0);
	lv_obj_set_style_border_width(next_b, 0, 0);
	lv_obj_add_event_cb(next_b, next_month_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *nl = lv_label_create(next_b);
	lv_label_set_text(nl, ">");
	lv_obj_set_style_text_font(nl, &font_ui_18, 0);
	lv_obj_center(nl);

	// Weekday header
	int gap = 3;
	int cell_w = (inner_w - gap * 6) / 7;
	int wd_y = top + 38;
	for (int i = 0; i < 7; i++) {
		wday_lbls[i] = lv_label_create(lunarpage_screen);
		lv_obj_set_pos(wday_lbls[i], pad_h + i * (cell_w + gap), wd_y);
		lv_obj_set_width(wday_lbls[i], cell_w);
		lv_obj_set_style_text_align(wday_lbls[i], LV_TEXT_ALIGN_CENTER, 0);
		lv_obj_set_style_text_font(wday_lbls[i], &font_ui_14, 0);
		lv_label_set_text(wday_lbls[i], tr(WDAY_KEYS[i]));
	}

	// Calendar 6x7 grid
	int grid_y = wd_y + 20;
	int avail_h = panel_h - grid_y - 104;
	int cell_h = (avail_h - gap * 5) / 6;
	if (cell_h > 42) cell_h = 42;
	if (cell_h < 28) cell_h = 28;
	int grid_h = cell_h * 6 + gap * 5;

	grid_box = lv_obj_create(lunarpage_screen);
	lv_obj_remove_style_all(grid_box);
	lv_obj_set_pos(grid_box, pad_h, grid_y);
	lv_obj_set_size(grid_box, inner_w, grid_h);
	lv_obj_set_scrollable(grid_box, false);
	lv_obj_add_event_cb(grid_box, grid_swipe_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(grid_box, grid_swipe_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(grid_box, grid_swipe_cb, LV_EVENT_PRESS_LOST, NULL);

	for (int i = 0; i < 42; i++) {
		int row = i / 7;
		int col = i % 7;
		cells[i] = lv_obj_create(grid_box);
		lv_obj_remove_style_all(cells[i]);
		lv_obj_set_pos(cells[i], col * (cell_w + gap), row * (cell_h + gap));
		lv_obj_set_size(cells[i], cell_w, cell_h);
		lv_obj_set_style_radius(cells[i], 7, 0);
		lv_obj_set_scrollable(cells[i], false);
		lv_obj_set_clickable(cells[i], true);
		lv_obj_set_event_bubble(cells[i], true);
		lv_obj_add_event_cb(cells[i], cell_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		cell_solar[i] = lv_label_create(cells[i]);
		lv_obj_set_style_text_font(cell_solar[i], &font_ui_14, 0);
		lv_obj_align(cell_solar[i], LV_ALIGN_TOP_MID, 0, 2);
		lv_obj_set_clickable(cell_solar[i], false);

		cell_lunar[i] = lv_label_create(cells[i]);
		lv_obj_set_style_text_font(cell_lunar[i], &font_clock_date, 0);
		lv_obj_align(cell_lunar[i], LV_ALIGN_BOTTOM_MID, 0, -2);
		lv_obj_set_clickable(cell_lunar[i], false);
	}

	// Bottom detail card
	int d_y = grid_y + grid_h + 8;
	int d_h = panel_h - d_y - 8;
	if (d_h < 76) d_h = 76;

	detail_card = lv_obj_create(lunarpage_screen);
	lv_obj_remove_style_all(detail_card);
	lv_obj_set_pos(detail_card, pad_h, d_y);
	lv_obj_set_size(detail_card, inner_w, d_h);
	lv_obj_set_style_bg_color(detail_card, theme()->panel, 0);
	lv_obj_set_style_bg_opa(detail_card, LV_OPA_80, 0);
	lv_obj_set_style_border_width(detail_card, 1, 0);
	lv_obj_set_style_border_color(detail_card, theme()->accent, 0);
	lv_obj_set_style_border_opa(detail_card, LV_OPA_40, 0);
	lv_obj_set_style_radius(detail_card, 12, 0);
	lv_obj_set_style_pad_hor(detail_card, 12, 0);
	lv_obj_set_style_pad_ver(detail_card, 8, 0);
	lv_obj_set_flex_flow(detail_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(detail_card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
	lv_obj_set_style_pad_row(detail_card, 2, 0);
	lv_obj_set_scrollable(detail_card, false);

	detail_solar = lv_label_create(detail_card);
	lv_obj_set_style_text_font(detail_solar, &font_ui_14, 0);
	lv_label_set_text(detail_solar, "");

	detail_lunar = lv_label_create(detail_card);
	lv_obj_set_style_text_font(detail_lunar, &font_ui_14, 0);
	lv_label_set_text(detail_lunar, "");

	detail_canchi = lv_label_create(detail_card);
	lv_obj_set_style_text_font(detail_canchi, &font_clock_date, 0);
	lv_label_set_text(detail_canchi, "");

	detail_hol_pill = lv_obj_create(detail_card);
	lv_obj_remove_style_all(detail_hol_pill);
	lv_obj_set_size(detail_hol_pill, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
	lv_obj_set_style_radius(detail_hol_pill, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_hor(detail_hol_pill, 10, 0);
	lv_obj_set_style_pad_ver(detail_hol_pill, 2, 0);
	lv_obj_set_style_margin_top(detail_hol_pill, 2, 0);
	lv_obj_set_hidden(detail_hol_pill, true);

	detail_hol_lbl = lv_label_create(detail_hol_pill);
	lv_obj_set_style_text_font(detail_hol_lbl, &font_clock_date, 0);
	lv_label_set_text(detail_hol_lbl, "");

	lv_obj_add_event_cb(lunarpage_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	theme_register_refresh(theme_refresh_cb);
	refresh_grid();
}
