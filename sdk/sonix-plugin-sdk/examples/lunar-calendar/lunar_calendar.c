/*
 * Vietnamese Lunar Calendar - External microSD Plugin for V3 Blade Nii
 *
 * Demonstrates:
 *  - Pure C UTC+7 Vietnamese lunar astronomical engine (self-contained)
 *  - Full interactive 320x480 LVGL 9.6.0 calendar UI (6x7 grid, swipe months,
 *    Tet Eve -> Day 3 crimson/gold highlight, Can Chi & holiday badge)
 *  - In-plugin "Show on Home Screen" toggle synced live via
 *    host->homescreen_set_subline()
 *  - System UI font inherited from active theme (never the Home clock font)
 *
 * Install to: <SD>/Plugins/lunar_calendar/{plugin.ini,plugin.so}
 */

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "lvgl/lvgl.h"
#include "sonix_plugin_api.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define VN_TZ 7.0
#define PLUGIN_ID "lunar_calendar"
#define CFG_SHOW_HOME "show_on_home"

/* ---- Self-contained Vietnamese Lunar Calendar (UTC+7) ---- */

typedef struct {
	int day;
	int month;
	int year;
	bool leap;
	bool is_tet_eve;
	int jd;
} lunar_date_t;

typedef enum {
	LUNAR_HOL_NONE = 0,
	LUNAR_HOL_TET,
	LUNAR_HOL_LUNAR,
	LUNAR_HOL_SOLAR,
} lunar_holiday_kind_t;

static int jd_from_date(int dd, int mm, int yy) {
	int a = (14 - mm) / 12;
	int y = yy + 4800 - a;
	int m = mm + 12 * a - 3;
	int jd = dd + (153 * m + 2) / 5 + 365 * y + y / 4 - y / 100 + y / 400 - 32045;
	if (jd < 2299161) {
		jd = dd + (153 * m + 2) / 5 + 365 * y + y / 4 - 32083;
	}
	return jd;
}

static int get_new_moon_day(int k, double tz) {
	double T = (double)k / 1236.85;
	double T2 = T * T;
	double T3 = T2 * T;
	double dr = M_PI / 180.0;
	double Jd1 = 2415020.75933 + 29.53058868 * (double)k + 0.0001178 * T2 - 0.000000155 * T3;
	Jd1 += 0.00033 * sin((166.56 + 132.87 * T - 0.009173 * T2) * dr);
	double M = 359.2242 + 29.10535608 * (double)k - 0.0000333 * T2 - 0.00000347 * T3;
	double Mpr = 306.0253 + 385.81691806 * (double)k + 0.0107306 * T2 + 0.00001236 * T3;
	double F = 21.2964 + 390.67050646 * (double)k - 0.0016528 * T2 - 0.00000239 * T3;
	double C1 = (0.1734 - 0.000393 * T) * sin(M * dr) + 0.0021 * sin(2.0 * dr * M);
	C1 -= 0.4068 * sin(Mpr * dr) - 0.0161 * sin(dr * 2.0 * Mpr);
	C1 -= 0.0004 * sin(dr * 3.0 * Mpr);
	C1 += 0.0104 * sin(dr * 2.0 * F) - 0.0051 * sin(dr * (M + Mpr));
	C1 -= 0.0074 * sin(dr * (M - Mpr)) - 0.0004 * sin(dr * (2.0 * F + M));
	C1 -= 0.0004 * sin(dr * (2.0 * F - M)) + 0.0006 * sin(dr * (2.0 * F + Mpr));
	C1 += 0.0010 * sin(dr * (2.0 * F - Mpr)) + 0.0005 * sin(dr * (2.0 * Mpr + M));
	double deltat = (T < -11.0)
		? (0.001 + 0.000839 * T + 0.0002261 * T2 - 0.00000845 * T3 - 0.000000081 * T * T3)
		: (-0.000278 + 0.000265 * T + 0.000262 * T2);
	return (int)floor(Jd1 + C1 - deltat + 0.5 + tz / 24.0);
}

static int get_sun_longitude(int jdn, double tz) {
	double T = ((double)jdn - 2451545.5 - tz / 24.0) / 36525.0;
	double T2 = T * T;
	double dr = M_PI / 180.0;
	double M = 357.52910 + 35999.05030 * T - 0.0001559 * T2 - 0.00000048 * T * T2;
	double L0 = 280.46645 + 36000.76983 * T + 0.0003032 * T2;
	double DL = (1.914600 - 0.004817 * T - 0.000014 * T2) * sin(dr * M);
	DL += (0.019993 - 0.000101 * T) * sin(dr * 2.0 * M) + 0.000290 * sin(dr * 3.0 * M);
	double L = (L0 + DL) * dr;
	L -= M_PI * 2.0 * floor(L / (M_PI * 2.0));
	return (int)floor(L / M_PI * 6.0);
}

static int get_lunar_month_11(int yy, double tz) {
	int off = jd_from_date(31, 12, yy) - 2415021;
	int k = (int)floor((double)off / 29.530588853);
	int nm = get_new_moon_day(k, tz);
	if (get_sun_longitude(nm, tz) >= 9) {
		nm = get_new_moon_day(k - 1, tz);
	}
	return nm;
}

static int get_leap_month_offset(int a11, double tz) {
	int k = (int)floor(((double)a11 - 2415021.076998695) / 29.530588853 + 0.5);
	int last = 0, i = 1;
	int arc = get_sun_longitude(get_new_moon_day(k + i, tz), tz);
	do {
		last = arc;
		i++;
		arc = get_sun_longitude(get_new_moon_day(k + i, tz), tz);
	} while (arc != last && i < 14);
	return i - 1;
}

static int solar_days_in_month(int mm, int yy) {
	static const int DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	if (mm < 1 || mm > 12) return 30;
	if (mm == 2 && ((yy % 4 == 0 && yy % 100 != 0) || (yy % 400 == 0))) return 29;
	return DAYS[mm - 1];
}

static int solar_weekday_mon0(int dd, int mm, int yy) {
	int w = jd_from_date(dd, mm, yy) % 7;
	return w < 0 ? w + 7 : w;
}

static void convert_core(int dd, int mm, int yy, lunar_date_t *out) {
	memset(out, 0, sizeof(*out));
	int jdn = jd_from_date(dd, mm, yy);
	out->jd = jdn;
	int k = (int)floor(((double)jdn - 2415021.076998695) / 29.530588853);
	int ms = get_new_moon_day(k + 1, VN_TZ);
	if (ms > jdn) ms = get_new_moon_day(k, VN_TZ);
	int a11 = get_lunar_month_11(yy, VN_TZ);
	int b11 = a11;
	int ly;
	if (a11 >= ms) {
		ly = yy;
		a11 = get_lunar_month_11(yy - 1, VN_TZ);
	} else {
		ly = yy + 1;
		b11 = get_lunar_month_11(yy + 1, VN_TZ);
	}
	int ld = jdn - ms + 1;
	int diff = (int)floor((double)(ms - a11) / 29.0);
	bool leap = false;
	int lm = diff + 11;
	if (b11 - a11 > 365) {
		int off = get_leap_month_offset(a11, VN_TZ);
		if (diff >= off) {
			lm = diff + 10;
			if (diff == off) leap = true;
		}
	}
	if (lm > 12) lm -= 12;
	if (lm >= 11 && diff < 4) ly -= 1;
	out->day = ld;
	out->month = lm;
	out->year = ly;
	out->leap = leap;
}

static void lunar_from_solar(int dd, int mm, int yy, lunar_date_t *out) {
	convert_core(dd, mm, yy, out);
	if (out->month == 12 && !out->leap) {
		int nd = dd + 1, nm = mm, ny = yy;
		if (nd > solar_days_in_month(nm, ny)) {
			nd = 1;
			nm++;
			if (nm > 12) { nm = 1; ny++; }
		}
		lunar_date_t next;
		convert_core(nd, nm, ny, &next);
		if (next.month == 1 && next.day == 1 && !next.leap) {
			out->is_tet_eve = true;
		}
	}
}

static const char *const CAN[10] = {
	"Gi\xC3\xA1p", "\xE1\xBA\xA4t", "B\xC3\xADnh", "\xC4\x90inh", "M\xE1\xBA\xADu",
	"K\xE1\xBB\xB7", "Canh", "T\xC3\xA2n", "Nh\xC3\xA2m", "Qu\xC3\xBD",
};
static const char *const CHI[12] = {
	"T\xC3\xBD", "S\xE1\xBB\xADu", "D\xE1\xBA\xA7n", "M\xC3\xA3o", "Th\xC3\xACn", "T\xE1\xBB\xB5",
	"Ng\xE1\xBB\x8D", "M\xC3\xB9i", "Th\xC3\xA2n", "D\xE1\xBA\xADu", "Tu\xE1\xBA\xA5t", "H\xE1\xBB\xA3i",
};

static void can_chi_year(int ly, char *out, size_t sz) {
	int c = (ly + 6) % 10; if (c < 0) c += 10;
	int ch = (ly + 8) % 12; if (ch < 0) ch += 12;
	snprintf(out, sz, "%s %s", CAN[c], CHI[ch]);
}

static void can_chi_month(int ly, int lm, char *out, size_t sz) {
	int c = (ly * 12 + lm + 3) % 10; if (c < 0) c += 10;
	int ch = (lm + 1) % 12; if (ch < 0) ch += 12;
	snprintf(out, sz, "%s %s", CAN[c], CHI[ch]);
}

static void can_chi_day(int jd, char *out, size_t sz) {
	int c = (jd + 9) % 10; if (c < 0) c += 10;
	int ch = (jd + 1) % 12; if (ch < 0) ch += 12;
	snprintf(out, sz, "%s %s", CAN[c], CHI[ch]);
}

static lunar_holiday_kind_t holiday_key(int s_day, int s_mon, const lunar_date_t *ld, const char **out_key) {
	if (out_key) *out_key = NULL;
	if (ld->is_tet_eve) { if (out_key) *out_key = "lunar_hol_tet_eve"; return LUNAR_HOL_TET; }
	if (!ld->leap && ld->month == 1 && ld->day >= 1 && ld->day <= 3) {
		static const char *const TET_KEYS[3] = {"lunar_hol_tet_1", "lunar_hol_tet_2", "lunar_hol_tet_3"};
		if (out_key) *out_key = TET_KEYS[ld->day - 1];
		return LUNAR_HOL_TET;
	}
	if (!ld->leap) {
		if (ld->month == 1 && ld->day == 15) { if (out_key) *out_key = "lunar_hol_nguyen_tieu"; return LUNAR_HOL_LUNAR; }
		if (ld->month == 3 && ld->day == 10) { if (out_key) *out_key = "lunar_hol_hung_kings"; return LUNAR_HOL_LUNAR; }
		if (ld->month == 4 && ld->day == 15) { if (out_key) *out_key = "lunar_hol_vesak"; return LUNAR_HOL_LUNAR; }
		if (ld->month == 5 && ld->day == 5) { if (out_key) *out_key = "lunar_hol_doan_ngo"; return LUNAR_HOL_LUNAR; }
		if (ld->month == 7 && ld->day == 15) { if (out_key) *out_key = "lunar_hol_vu_lan"; return LUNAR_HOL_LUNAR; }
		if (ld->month == 8 && ld->day == 15) { if (out_key) *out_key = "lunar_hol_mid_autumn"; return LUNAR_HOL_LUNAR; }
		if (ld->month == 12 && ld->day == 23) { if (out_key) *out_key = "lunar_hol_kitchen_gods"; return LUNAR_HOL_LUNAR; }
	}
	if (s_mon == 1 && s_day == 1) { if (out_key) *out_key = "lunar_hol_new_year"; return LUNAR_HOL_SOLAR; }
	if (s_mon == 4 && s_day == 30) { if (out_key) *out_key = "lunar_hol_reunification"; return LUNAR_HOL_SOLAR; }
	if (s_mon == 5 && s_day == 1) { if (out_key) *out_key = "lunar_hol_labor_day"; return LUNAR_HOL_SOLAR; }
	if (s_mon == 9 && s_day == 2) { if (out_key) *out_key = "lunar_hol_national_day"; return LUNAR_HOL_SOLAR; }
	return LUNAR_HOL_NONE;
}

/* ---- Plugin State & UI ---- */

static const sonix_plugin_host_t *g_host = NULL;
static bool g_show_on_home = true;
static lv_timer_t *g_subline_timer = NULL;
static int g_last_pushed_day = -1;

static lv_obj_t *g_screen = NULL;
static lv_obj_t *g_month_lbl = NULL;
static lv_obj_t *g_home_sw = NULL;
static lv_obj_t *g_cells[42];
static lv_obj_t *g_cell_solar[42];
static lv_obj_t *g_cell_lunar[42];
static int g_cell_d[42], g_cell_m[42], g_cell_y[42];

static lv_obj_t *g_detail_solar = NULL;
static lv_obj_t *g_detail_lunar = NULL;
static lv_obj_t *g_detail_canchi = NULL;
static lv_obj_t *g_detail_hol = NULL;

static int g_today_d, g_today_m, g_today_y;
static int g_view_m, g_view_y;
static int g_sel_d, g_sel_m, g_sel_y;

static lv_point_t g_swipe_start;
static bool g_swipe_tracking;
static bool g_swipe_consumed;

static const char *safe_tr(const char *key, const char *fallback) {
	if (!g_host || !g_host->tr) return fallback;
	const char *v = g_host->tr(key);
	if (!v || !v[0] || strcmp(v, key) == 0) return fallback;
	return v;
}

static void read_today(void) {
	time_t now = time(NULL);
	struct tm local;
	if (localtime_r(&now, &local)) {
		g_today_d = local.tm_mday;
		g_today_m = local.tm_mon + 1;
		g_today_y = local.tm_year + 1900;
	} else {
		g_today_d = 1;
		g_today_m = 1;
		g_today_y = 2027;
	}
}

static void push_home_subline(bool force) {
	if (!g_host || !g_host->homescreen_set_subline) return;
	if (!g_show_on_home) {
		g_host->homescreen_set_subline(PLUGIN_ID, "", 0);
		g_last_pushed_day = -1;
		return;
	}
	read_today();
	if (!force && g_last_pushed_day == g_today_d) return;
	g_last_pushed_day = g_today_d;

	lunar_date_t ld;
	lunar_from_solar(g_today_d, g_today_m, g_today_y, &ld);
	char ccy[32];
	can_chi_year(ld.year, ccy, sizeof(ccy));
	const char *hk = NULL;
	lunar_holiday_kind_t kind = holiday_key(g_today_d, g_today_m, &ld, &hk);

	char buf[128];
	if (kind != LUNAR_HOL_NONE && hk) {
		snprintf(buf, sizeof(buf), "%d/%d%s \xC2\xB7 %s \xC2\xB7 %s",
				 ld.day, ld.month, ld.leap ? "*" : "", ccy, safe_tr(hk, hk));
	} else {
		snprintf(buf, sizeof(buf), "%d/%d%s \xC2\xB7 %s",
				 ld.day, ld.month, ld.leap ? "*" : "", ccy);
	}
	g_host->homescreen_set_subline(PLUGIN_ID, buf, kind == LUNAR_HOL_TET ? 0xFFD700u : 0xC8DCFFu);
}

static void subline_timer_cb(lv_timer_t *t) {
	(void)t;
	push_home_subline(false);
}

static void refresh_detail(void) {
	if (!g_detail_solar) return;
	lunar_date_t ld;
	lunar_from_solar(g_sel_d, g_sel_m, g_sel_y, &ld);
	char ccy[32], ccm[32], ccd[32];
	can_chi_year(ld.year, ccy, sizeof(ccy));
	can_chi_month(ld.year, ld.month, ccm, sizeof(ccm));
	can_chi_day(ld.jd, ccd, sizeof(ccd));

	char s1[96], s2[96], s3[128];
	snprintf(s1, sizeof(s1), "%s: %02d/%02d/%04d", safe_tr("lunar_solar", "Solar"), g_sel_d, g_sel_m, g_sel_y);
	snprintf(s2, sizeof(s2), "%s: %02d/%02d%s/%04d (%s)",
			 safe_tr("lunar_lunar", "Lunar"), ld.day, ld.month, ld.leap ? "*" : "", ld.year, ccy);
	snprintf(s3, sizeof(s3), "%s: %s · %s: %s",
			 safe_tr("lunar_day", "Day"), ccd, safe_tr("lunar_month", "Month"), ccm);
	lv_label_set_text(g_detail_solar, s1);
	lv_label_set_text(g_detail_lunar, s2);
	lv_label_set_text(g_detail_canchi, s3);

	const char *hk = NULL;
	lunar_holiday_kind_t kind = holiday_key(g_sel_d, g_sel_m, &ld, &hk);
	if (kind != LUNAR_HOL_NONE && hk) {
		lv_label_set_text(g_detail_hol, safe_tr(hk, hk));
		lv_obj_set_style_text_color(g_detail_hol,
									kind == LUNAR_HOL_TET ? lv_color_hex(0xFFD700) : lv_color_hex(0x38BDF8), 0);
		lv_obj_remove_flag(g_detail_hol, LV_OBJ_FLAG_HIDDEN);
	} else {
		lv_obj_add_flag(g_detail_hol, LV_OBJ_FLAG_HIDDEN);
	}
}

static void refresh_grid(void) {
	if (!g_month_lbl) return;
	char mbuf[32];
	snprintf(mbuf, sizeof(mbuf), "%02d / %04d", g_view_m, g_view_y);
	lv_label_set_text(g_month_lbl, mbuf);

	int first_w = solar_weekday_mon0(1, g_view_m, g_view_y);
	int days_cur = solar_days_in_month(g_view_m, g_view_y);
	int pm = g_view_m - 1, py = g_view_y;
	if (pm < 1) { pm = 12; py--; }
	int days_prev = solar_days_in_month(pm, py);
	int nm = g_view_m + 1, ny = g_view_y;
	if (nm > 12) { nm = 1; ny++; }

	for (int i = 0; i < 42; i++) {
		int d, m, y;
		bool in_cur = true;
		if (i < first_w) {
			d = days_prev - first_w + i + 1;
			m = pm; y = py; in_cur = false;
		} else if (i < first_w + days_cur) {
			d = i - first_w + 1;
			m = g_view_m; y = g_view_y;
		} else {
			d = i - (first_w + days_cur) + 1;
			m = nm; y = ny; in_cur = false;
		}
		g_cell_d[i] = d; g_cell_m[i] = m; g_cell_y[i] = y;

		lunar_date_t ld;
		lunar_from_solar(d, m, y, &ld);
		const char *hk = NULL;
		lunar_holiday_kind_t kind = holiday_key(d, m, &ld, &hk);
		bool is_today = (d == g_today_d && m == g_today_m && y == g_today_y);
		bool is_sel = (d == g_sel_d && m == g_sel_m && y == g_sel_y);
		bool is_sun = (i % 7 == 6);

		char sb[8], lb[12];
		snprintf(sb, sizeof(sb), "%d", d);
		if (ld.day == 1) snprintf(lb, sizeof(lb), "%d/%d", ld.day, ld.month);
		else snprintf(lb, sizeof(lb), "%d", ld.day);
		lv_label_set_text(g_cell_solar[i], sb);
		lv_label_set_text(g_cell_lunar[i], lb);

		lv_color_t bg = lv_color_hex(0x1E293B);
		lv_opa_t bg_opa = in_cur ? LV_OPA_60 : LV_OPA_20;
		lv_color_t bd = lv_color_hex(0x64748B);
		int bd_w = 0;
		lv_color_t sc = is_sun ? lv_color_hex(0xF87171) : lv_color_white();
		lv_color_t lc = (ld.day == 1 || ld.day == 15) ? lv_color_hex(0x60A5FA) : lv_color_hex(0xCBD5E1);
		lv_opa_t topa = in_cur ? LV_OPA_COVER : LV_OPA_40;

		if (kind == LUNAR_HOL_TET) {
			bg = lv_color_hex(0x991B1B);
			bg_opa = in_cur ? LV_OPA_90 : LV_OPA_50;
			bd = lv_color_hex(0xF59E0B);
			bd_w = 1;
			sc = lv_color_hex(0xFFD700);
			lc = lv_color_hex(0xFFE066);
		} else if (kind == LUNAR_HOL_LUNAR) {
			bg = lv_color_hex(0x92400E);
			bg_opa = in_cur ? LV_OPA_60 : LV_OPA_30;
			bd = lv_color_hex(0xF59E0B);
			bd_w = 1;
			lc = lv_color_hex(0xFDE68A);
		} else if (kind == LUNAR_HOL_SOLAR) {
			bg = lv_color_hex(0x0369A1);
			bg_opa = in_cur ? LV_OPA_60 : LV_OPA_30;
			bd = lv_color_hex(0x38BDF8);
			bd_w = 1;
			lc = lv_color_hex(0xBAE6FD);
		}
		if (is_today) { bd = lv_color_hex(0x38BDF8); bd_w = 2; }
		if (is_sel) { bd = (kind == LUNAR_HOL_TET) ? lv_color_hex(0xFFD700) : lv_color_white(); bd_w = 2; }

		lv_obj_set_style_bg_color(g_cells[i], bg, 0);
		lv_obj_set_style_bg_opa(g_cells[i], bg_opa, 0);
		lv_obj_set_style_border_color(g_cells[i], bd, 0);
		lv_obj_set_style_border_width(g_cells[i], bd_w, 0);
		lv_obj_set_style_text_color(g_cell_solar[i], sc, 0);
		lv_obj_set_style_text_opa(g_cell_solar[i], topa, 0);
		lv_obj_set_style_text_color(g_cell_lunar[i], lc, 0);
		lv_obj_set_style_text_opa(g_cell_lunar[i], topa, 0);
	}
	refresh_detail();
}

static void step_month(int delta) {
	g_view_m += delta;
	if (g_view_m < 1) { g_view_m = 12; g_view_y--; }
	if (g_view_m > 12) { g_view_m = 1; g_view_y++; }
	if (g_view_y < 1901) g_view_y = 1901;
	if (g_view_y > 2099) g_view_y = 2099;
	g_sel_m = g_view_m; g_sel_y = g_view_y;
	int md = solar_days_in_month(g_sel_m, g_sel_y);
	if (g_sel_d > md) g_sel_d = md;
	refresh_grid();
}

static void back_cb(lv_event_t *e) { (void)e; if (g_host && g_host->screen_back) g_host->screen_back(); }
static void prev_cb(lv_event_t *e) { (void)e; step_month(-1); }
static void next_cb(lv_event_t *e) { (void)e; step_month(1); }
static void today_cb(lv_event_t *e) {
	(void)e; read_today();
	g_view_m = g_sel_m = g_today_m; g_view_y = g_sel_y = g_today_y; g_sel_d = g_today_d;
	refresh_grid();
}
static void home_sw_cb(lv_event_t *e) {
	g_show_on_home = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED);
	if (g_host) {
		g_host->config_set(PLUGIN_ID, CFG_SHOW_HOME, g_show_on_home ? "1" : "0");
		g_host->config_save();
	}
	push_home_subline(true);
}
static void cell_cb(lv_event_t *e) {
	if (g_swipe_consumed) { g_swipe_consumed = false; return; }
	int i = (int)(intptr_t)lv_event_get_user_data(e);
	if (i < 0 || i >= 42) return;
	g_sel_d = g_cell_d[i]; g_sel_m = g_cell_m[i]; g_sel_y = g_cell_y[i];
	g_view_m = g_sel_m; g_view_y = g_sel_y;
	refresh_grid();
}
static void swipe_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;
	if (code == LV_EVENT_PRESSED) {
		lv_indev_get_point(indev, &g_swipe_start);
		g_swipe_tracking = true; g_swipe_consumed = false;
	} else if (code == LV_EVENT_RELEASED && g_swipe_tracking) {
		g_swipe_tracking = false;
		lv_point_t pt; lv_indev_get_point(indev, &pt);
		int dx = pt.x - g_swipe_start.x, dy = pt.y - g_swipe_start.y;
		if (LV_ABS(dx) > 48 && LV_ABS(dx) > LV_ABS(dy) * 2) {
			g_swipe_consumed = true;
			step_month(dx < 0 ? 1 : -1);
		}
	} else if (code == LV_EVENT_PRESS_LOST) {
		g_swipe_tracking = false;
	}
}

static void build_ui(void) {
	int w = g_host->screen_width > 0 ? g_host->screen_width : 320;
	int h = g_host->screen_height > 0 ? g_host->screen_height : 480;
	int pad = 8;
	int iw = w - pad * 2;

	g_screen = (lv_obj_t *)g_host->screen_create();
	lv_obj_set_style_bg_color(g_screen, lv_color_hex(0x0F172A), 0);
	lv_obj_set_style_bg_opa(g_screen, LV_OPA_COVER, 0);
	lv_obj_remove_flag(g_screen, LV_OBJ_FLAG_SCROLLABLE);

	/* Header */
	lv_obj_t *hdr = lv_obj_create(g_screen);
	lv_obj_remove_style_all(hdr);
	lv_obj_set_pos(hdr, pad, 28);
	lv_obj_set_size(hdr, iw, 34);
	lv_obj_set_flex_flow(hdr, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(hdr, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *bk = lv_btn_create(hdr);
	lv_obj_set_size(bk, 38, 30);
	lv_obj_set_style_bg_color(bk, lv_color_hex(0x1E293B), 0);
	lv_obj_set_style_radius(bk, 8, 0);
	lv_obj_add_event_cb(bk, back_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *bkl = lv_label_create(bk); lv_label_set_text(bkl, "<"); lv_obj_center(bkl);

	lv_obj_t *ttl = lv_label_create(hdr);
	lv_label_set_text(ttl, safe_tr("lunar_calendar", "Lunar Calendar"));
	lv_obj_set_style_text_color(ttl, lv_color_white(), 0);

	lv_obj_t *td = lv_btn_create(hdr);
	lv_obj_set_size(td, LV_SIZE_CONTENT, 30);
	lv_obj_set_style_pad_hor(td, 10, 0);
	lv_obj_set_style_radius(td, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(td, lv_color_hex(0x2563EB), 0);
	lv_obj_add_event_cb(td, today_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *tdl = lv_label_create(td); lv_label_set_text(tdl, safe_tr("lunar_today", "Today")); lv_obj_center(tdl);

	/* Month navigator */
	lv_obj_t *nav = lv_obj_create(g_screen);
	lv_obj_remove_style_all(nav);
	lv_obj_set_pos(nav, pad, 66);
	lv_obj_set_size(nav, iw, 32);
	lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(nav, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *pb = lv_btn_create(nav);
	lv_obj_set_size(pb, 36, 28); lv_obj_set_style_bg_color(pb, lv_color_hex(0x1E293B), 0);
	lv_obj_add_event_cb(pb, prev_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *pl = lv_label_create(pb); lv_label_set_text(pl, "<"); lv_obj_center(pl);

	g_month_lbl = lv_label_create(nav);
	lv_obj_set_style_text_color(g_month_lbl, lv_color_white(), 0);

	lv_obj_t *nb = lv_btn_create(nav);
	lv_obj_set_size(nb, 36, 28); lv_obj_set_style_bg_color(nb, lv_color_hex(0x1E293B), 0);
	lv_obj_add_event_cb(nb, next_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *nl = lv_label_create(nb); lv_label_set_text(nl, ">"); lv_obj_center(nl);

	/* Weekdays */
	static const char *const WD[7] = {"T2", "T3", "T4", "T5", "T6", "T7", "CN"};
	int gap = 3;
	int cw = (iw - gap * 6) / 7;
	for (int i = 0; i < 7; i++) {
		lv_obj_t *l = lv_label_create(g_screen);
		lv_obj_set_pos(l, pad + i * (cw + gap), 102);
		lv_obj_set_width(l, cw);
		lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
		lv_obj_set_style_text_color(l, i == 6 ? lv_color_hex(0xF87171) : lv_color_hex(0x94A3B8), 0);
		lv_label_set_text(l, WD[i]);
	}

	/* 6x7 Grid */
	int gy = 122;
	int ch = 36;
	int gh = ch * 6 + gap * 5;
	lv_obj_t *grid = lv_obj_create(g_screen);
	lv_obj_remove_style_all(grid);
	lv_obj_set_pos(grid, pad, gy);
	lv_obj_set_size(grid, iw, gh);
	lv_obj_remove_flag(grid, LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_add_event_cb(grid, swipe_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(grid, swipe_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(grid, swipe_cb, LV_EVENT_PRESS_LOST, NULL);

	for (int i = 0; i < 42; i++) {
		int r = i / 7, c = i % 7;
		g_cells[i] = lv_obj_create(grid);
		lv_obj_remove_style_all(g_cells[i]);
		lv_obj_set_pos(g_cells[i], c * (cw + gap), r * (ch + gap));
		lv_obj_set_size(g_cells[i], cw, ch);
		lv_obj_set_style_radius(g_cells[i], 6, 0);
		lv_obj_remove_flag(g_cells[i], LV_OBJ_FLAG_SCROLLABLE);
		lv_obj_add_flag(g_cells[i], LV_OBJ_FLAG_CLICKABLE);
		lv_obj_add_flag(g_cells[i], LV_OBJ_FLAG_EVENT_BUBBLE);
		lv_obj_add_event_cb(g_cells[i], cell_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		g_cell_solar[i] = lv_label_create(g_cells[i]);
		lv_obj_align(g_cell_solar[i], LV_ALIGN_TOP_MID, 0, 1);
		lv_obj_remove_flag(g_cell_solar[i], LV_OBJ_FLAG_CLICKABLE);

		g_cell_lunar[i] = lv_label_create(g_cells[i]);
		lv_obj_align(g_cell_lunar[i], LV_ALIGN_BOTTOM_MID, 0, -1);
		lv_obj_remove_flag(g_cell_lunar[i], LV_OBJ_FLAG_CLICKABLE);
	}

	/* Detail card */
	int dy = gy + gh + 8;
	lv_obj_t *card = lv_obj_create(g_screen);
	lv_obj_remove_style_all(card);
	lv_obj_set_pos(card, pad, dy);
	lv_obj_set_size(card, iw, 74);
	lv_obj_set_style_bg_color(card, lv_color_hex(0x1E293B), 0);
	lv_obj_set_style_bg_opa(card, LV_OPA_90, 0);
	lv_obj_set_style_radius(card, 10, 0);
	lv_obj_set_style_pad_hor(card, 10, 0);
	lv_obj_set_style_pad_ver(card, 6, 0);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(card, 2, 0);
	lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);

	g_detail_solar = lv_label_create(card); lv_obj_set_style_text_color(g_detail_solar, lv_color_white(), 0);
	g_detail_lunar = lv_label_create(card); lv_obj_set_style_text_color(g_detail_lunar, lv_color_hex(0x93C5FD), 0);
	g_detail_canchi = lv_label_create(card); lv_obj_set_style_text_color(g_detail_canchi, lv_color_hex(0xCBD5E1), 0);
	g_detail_hol = lv_label_create(card); lv_obj_add_flag(g_detail_hol, LV_OBJ_FLAG_HIDDEN);

	/* In-plugin Home Screen toggle */
	lv_obj_t *row = lv_obj_create(g_screen);
	lv_obj_remove_style_all(row);
	lv_obj_set_pos(row, pad, h - 46);
	lv_obj_set_size(row, iw, 38);
	lv_obj_set_style_bg_color(row, lv_color_hex(0x1E293B), 0);
	lv_obj_set_style_bg_opa(row, LV_OPA_90, 0);
	lv_obj_set_style_radius(row, 10, 0);
	lv_obj_set_style_pad_hor(row, 12, 0);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *hl = lv_label_create(row);
	lv_label_set_text(hl, safe_tr("homescreen_show_lunar", "Show on Home Screen"));
	lv_obj_set_style_text_color(hl, lv_color_white(), 0);

	g_home_sw = lv_switch_create(row);
	lv_obj_set_size(g_home_sw, 44, 24);
	if (g_show_on_home) lv_obj_add_state(g_home_sw, LV_STATE_CHECKED);
	lv_obj_add_event_cb(g_home_sw, home_sw_cb, LV_EVENT_VALUE_CHANGED, NULL);
}

static bool lunar_init(const sonix_plugin_host_t *host) {
	g_host = host;
	if (!host || host->abi_version != SONIX_PLUGIN_ABI_VERSION) return false;
	const char *v = host->config_get(PLUGIN_ID, CFG_SHOW_HOME, "1");
	g_show_on_home = (v && strcmp(v, "0") != 0 && strcasecmp(v, "false") != 0);
	read_today();
	g_view_m = g_sel_m = g_today_m;
	g_view_y = g_sel_y = g_today_y;
	g_sel_d = g_today_d;
	push_home_subline(true);
	g_subline_timer = lv_timer_create(subline_timer_cb, 3600000, NULL);
	return true;
}

static void lunar_open(void) {
	if (!g_host || !g_host->screen_create || !g_host->screen_switch) return;
	if (!g_screen) build_ui();
	read_today();
	refresh_grid();
	if (g_home_sw) {
		if (g_show_on_home) lv_obj_add_state(g_home_sw, LV_STATE_CHECKED);
		else lv_obj_remove_state(g_home_sw, LV_STATE_CHECKED);
	}
	g_host->screen_switch(g_screen);
}

static void lunar_deinit(void) {
	if (g_subline_timer) {
		lv_timer_delete(g_subline_timer);
		g_subline_timer = NULL;
	}
	if (g_host && g_host->homescreen_set_subline) {
		g_host->homescreen_set_subline(PLUGIN_ID, "", 0);
	}
	if (g_screen) {
		lv_obj_delete(g_screen);
		g_screen = NULL;
		g_month_lbl = NULL;
		g_home_sw = NULL;
		g_detail_solar = NULL;
	}
	g_host = NULL;
}

static const sonix_plugin_info_t g_info = {
	.abi_version = SONIX_PLUGIN_ABI_VERSION,
	.id = PLUGIN_ID,
	.name = "Vietnamese Lunar Calendar",
	.version = "1.0.0",
	.author = "V3 Blade Nii",
	.description = "Traditional Vietnamese Lunar Calendar (UTC+7) with Home Screen date hook.",
	.on_init = lunar_init,
	.on_open = lunar_open,
	.on_deinit = lunar_deinit,
};

const sonix_plugin_info_t *sonix_plugin_register(void) {
	return &g_info;
}
