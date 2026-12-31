#include "lunar.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

// Ho Ngoc Duc's astronomical Vietnamese Lunar Calendar algorithm (UTC+7).
// References: https://www.informatik.uni-leipzig.de/~duc/amlich/

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define VN_TZ 7.0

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

static int get_new_moon_day(int k, double time_zone) {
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
	C1 = C1 - 0.4068 * sin(Mpr * dr) + 0.0161 * sin(dr * 2.0 * Mpr);
	C1 = C1 - 0.0004 * sin(dr * 3.0 * Mpr);
	C1 = C1 + 0.0104 * sin(dr * 2.0 * F) - 0.0051 * sin(dr * (M + Mpr));
	C1 = C1 - 0.0074 * sin(dr * (M - Mpr)) + 0.0004 * sin(dr * (2.0 * F + M));
	C1 = C1 - 0.0004 * sin(dr * (2.0 * F - M)) - 0.0006 * sin(dr * (2.0 * F + Mpr));
	C1 = C1 + 0.0010 * sin(dr * (2.0 * F - Mpr)) + 0.0005 * sin(dr * (2.0 * Mpr + M));
	double deltat;
	if (T < -11.0) {
		deltat = 0.001 + 0.000839 * T + 0.0002261 * T2 - 0.00000845 * T3 - 0.000000081 * T * T3;
	} else {
		deltat = -0.000278 + 0.000265 * T + 0.000262 * T2;
	}
	double JdNew = Jd1 + C1 - deltat;
	return (int)floor(JdNew + 0.5 + time_zone / 24.0);
}

static int get_sun_longitude(int jdn, double time_zone) {
	double T = ((double)jdn - 2451545.5 - time_zone / 24.0) / 36525.0;
	double T2 = T * T;
	double dr = M_PI / 180.0;
	double M = 357.52910 + 35999.05030 * T - 0.0001559 * T2 - 0.00000048 * T * T2;
	double L0 = 280.46645 + 36000.76983 * T + 0.0003032 * T2;
	double DL = (1.914600 - 0.004817 * T - 0.000014 * T2) * sin(dr * M);
	DL += (0.019993 - 0.000101 * T) * sin(dr * 2.0 * M) + 0.000290 * sin(dr * 3.0 * M);
	double L = (L0 + DL) * dr;
	L = L - M_PI * 2.0 * floor(L / (M_PI * 2.0));
	return (int)floor(L / M_PI * 6.0);
}

static int get_lunar_month_11(int yy, double time_zone) {
	int off = jd_from_date(31, 12, yy) - 2415021;
	int k = (int)floor((double)off / 29.530588853);
	int nm = get_new_moon_day(k, time_zone);
	int sun_long = get_sun_longitude(nm, time_zone);
	if (sun_long >= 9) {
		nm = get_new_moon_day(k - 1, time_zone);
	}
	return nm;
}

static int get_leap_month_offset(int a11, double time_zone) {
	int k = (int)floor(((double)a11 - 2415021.076998695) / 29.530588853 + 0.5);
	int last = 0;
	int i = 1;
	int arc = get_sun_longitude(get_new_moon_day(k + i, time_zone), time_zone);
	do {
		last = arc;
		i++;
		arc = get_sun_longitude(get_new_moon_day(k + i, time_zone), time_zone);
	} while (arc != last && i < 14);
	return i - 1;
}

static void convert_core(int dd, int mm, int yy, lunar_date_t *out) {
	memset(out, 0, sizeof(*out));
	int day_number = jd_from_date(dd, mm, yy);
	out->jd = day_number;

	int k = (int)floor(((double)day_number - 2415021.076998695) / 29.530588853);
	int month_start = get_new_moon_day(k + 1, VN_TZ);
	if (month_start > day_number) {
		month_start = get_new_moon_day(k, VN_TZ);
	}

	int a11 = get_lunar_month_11(yy, VN_TZ);
	int b11 = a11;
	int lunar_year;
	if (a11 >= month_start) {
		lunar_year = yy;
		a11 = get_lunar_month_11(yy - 1, VN_TZ);
	} else {
		lunar_year = yy + 1;
		b11 = get_lunar_month_11(yy + 1, VN_TZ);
	}

	int lunar_day = day_number - month_start + 1;
	int diff = (int)floor((double)(month_start - a11) / 29.0);
	bool lunar_leap = false;
	int lunar_month = diff + 11;

	if (b11 - a11 > 365) {
		int leap_month_diff = get_leap_month_offset(a11, VN_TZ);
		if (diff >= leap_month_diff) {
			lunar_month = diff + 10;
			if (diff == leap_month_diff) {
				lunar_leap = true;
			}
		}
	}
	if (lunar_month > 12) {
		lunar_month -= 12;
	}
	if (lunar_month >= 11 && diff < 4) {
		lunar_year -= 1;
	}

	out->day = lunar_day;
	out->month = lunar_month;
	out->year = lunar_year;
	out->leap = lunar_leap;
}

int lunar_solar_days_in_month(int mm, int yy) {
	static const int DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	if (mm < 1 || mm > 12) return 30;
	if (mm == 2 && ((yy % 4 == 0 && yy % 100 != 0) || (yy % 400 == 0))) {
		return 29;
	}
	return DAYS[mm - 1];
}

int lunar_solar_weekday_mon0(int dd, int mm, int yy) {
	int jd = jd_from_date(dd, mm, yy);
	// JD 0 was Monday; (jd % 7) gives 0=Mon, 1=Tue, ..., 6=Sun.
	int w = jd % 7;
	return w < 0 ? w + 7 : w;
}

void lunar_from_solar(int dd, int mm, int yy, lunar_date_t *out) {
	if (!out) return;
	convert_core(dd, mm, yy, out);
	if (out->month == 12 && !out->leap) {
		int nd = dd + 1, nm = mm, ny = yy;
		if (nd > lunar_solar_days_in_month(nm, ny)) {
			nd = 1;
			nm++;
			if (nm > 12) {
				nm = 1;
				ny++;
			}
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

void lunar_can_chi_year(int lunar_year, char *out, size_t sz) {
	if (!out || sz == 0) return;
	int c = (lunar_year + 6) % 10;
	int ch = (lunar_year + 8) % 12;
	if (c < 0) c += 10;
	if (ch < 0) ch += 12;
	snprintf(out, sz, "%s %s", CAN[c], CHI[ch]);
}

void lunar_can_chi_month(int lunar_year, int lunar_month, char *out, size_t sz) {
	if (!out || sz == 0) return;
	int c = (lunar_year * 12 + lunar_month + 3) % 10;
	int ch = (lunar_month + 1) % 12;
	if (c < 0) c += 10;
	if (ch < 0) ch += 12;
	snprintf(out, sz, "%s %s", CAN[c], CHI[ch]);
}

void lunar_can_chi_day(int jd, char *out, size_t sz) {
	if (!out || sz == 0) return;
	int c = (jd + 9) % 10;
	int ch = (jd + 1) % 12;
	if (c < 0) c += 10;
	if (ch < 0) ch += 12;
	snprintf(out, sz, "%s %s", CAN[c], CHI[ch]);
}

lunar_holiday_kind_t lunar_holiday_key(int s_day, int s_mon, const lunar_date_t *ld, const char **out_key) {
	if (out_key) *out_key = NULL;
	if (!ld) return LUNAR_HOL_NONE;

	// Tết Nguyên Đán (Giao thừa 29/30 Tết through Mùng 3 Tết)
	if (ld->is_tet_eve) {
		if (out_key) *out_key = "lunar_hol_tet_eve";
		return LUNAR_HOL_TET;
	}
	if (!ld->leap && ld->month == 1) {
		if (ld->day == 1) {
			if (out_key) *out_key = "lunar_hol_tet_1";
			return LUNAR_HOL_TET;
		}
		if (ld->day == 2) {
			if (out_key) *out_key = "lunar_hol_tet_2";
			return LUNAR_HOL_TET;
		}
		if (ld->day == 3) {
			if (out_key) *out_key = "lunar_hol_tet_3";
			return LUNAR_HOL_TET;
		}
	}

	// Traditional Vietnamese Lunar holidays
	if (!ld->leap) {
		if (ld->month == 1 && ld->day == 15) {
			if (out_key) *out_key = "lunar_hol_nguyen_tieu";
			return LUNAR_HOL_LUNAR;
		}
		if (ld->month == 3 && ld->day == 10) {
			if (out_key) *out_key = "lunar_hol_hung_kings";
			return LUNAR_HOL_LUNAR;
		}
		if (ld->month == 4 && ld->day == 15) {
			if (out_key) *out_key = "lunar_hol_vesak";
			return LUNAR_HOL_LUNAR;
		}
		if (ld->month == 5 && ld->day == 5) {
			if (out_key) *out_key = "lunar_hol_doan_ngo";
			return LUNAR_HOL_LUNAR;
		}
		if (ld->month == 7 && ld->day == 15) {
			if (out_key) *out_key = "lunar_hol_vu_lan";
			return LUNAR_HOL_LUNAR;
		}
		if (ld->month == 8 && ld->day == 15) {
			if (out_key) *out_key = "lunar_hol_mid_autumn";
			return LUNAR_HOL_LUNAR;
		}
		if (ld->month == 12 && ld->day == 23) {
			if (out_key) *out_key = "lunar_hol_kitchen_gods";
			return LUNAR_HOL_LUNAR;
		}
	}

	// Vietnamese Solar public holidays
	if (s_mon == 1 && s_day == 1) {
		if (out_key) *out_key = "lunar_hol_new_year";
		return LUNAR_HOL_SOLAR;
	}
	if (s_mon == 4 && s_day == 30) {
		if (out_key) *out_key = "lunar_hol_reunification";
		return LUNAR_HOL_SOLAR;
	}
	if (s_mon == 5 && s_day == 1) {
		if (out_key) *out_key = "lunar_hol_labor_day";
		return LUNAR_HOL_SOLAR;
	}
	if (s_mon == 9 && s_day == 2) {
		if (out_key) *out_key = "lunar_hol_national_day";
		return LUNAR_HOL_SOLAR;
	}

	return LUNAR_HOL_NONE;
}

void lunar_format_short(int dd, int mm, int yy, char *out, size_t sz) {
	if (!out || sz == 0) return;
	lunar_date_t ld;
	lunar_from_solar(dd, mm, yy, &ld);
	char cc_year[32];
	lunar_can_chi_year(ld.year, cc_year, sizeof(cc_year));
	snprintf(out, sz, "%d/%d%s \xC2\xB7 %s", ld.day, ld.month, ld.leap ? "*" : "", cc_year);
}
