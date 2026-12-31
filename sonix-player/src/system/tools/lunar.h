#ifndef LUNAR_H
#define LUNAR_H

#include <stdbool.h>
#include <stddef.h>

// Vietnamese Lunar Calendar (UTC+7, Ho Ngoc Duc astronomical algorithm).
// Pure C, zero LVGL dependency. Accurate for solar years 1900..2100.

typedef struct {
	int day;         // 1..30
	int month;       // 1..12
	int year;        // Lunar year (e.g. 2026)
	bool leap;       // true if leap month (tháng nhuận)
	int jd;          // Julian day number of this solar date
	bool is_tet_eve; // true on 29/12 or 30/12 (Giao thừa — day before 1/1 Lunar)
} lunar_date_t;

typedef enum {
	LUNAR_HOL_NONE = 0,
	LUNAR_HOL_TET,   // Giao thừa (29/30 Tết) through Mùng 3 Tết (red bg + gold text)
	LUNAR_HOL_LUNAR, // Other traditional Vietnamese lunar holidays
	LUNAR_HOL_SOLAR, // Vietnamese solar public holidays
} lunar_holiday_kind_t;

// Convert solar date (dd: 1..31, mm: 1..12, yy: 1900..2100) to Vietnamese lunar date.
void lunar_from_solar(int dd, int mm, int yy, lunar_date_t *out);

// Sexagenary cycle (Can Chi) names in Vietnamese UTF-8.
void lunar_can_chi_year(int lunar_year, char *out, size_t sz);
void lunar_can_chi_month(int lunar_year, int lunar_month, char *out, size_t sz);
void lunar_can_chi_day(int jd, char *out, size_t sz);

// Returns the holiday category and writes its translation key (e.g. "lunar_hol_tet_1")
// to *out_key (or NULL when not a holiday).
lunar_holiday_kind_t lunar_holiday_key(int s_day, int s_mon, const lunar_date_t *ld, const char **out_key);

// Formats a concise lunar date for Home Screen, e.g. "22/11 · Bính Ngọ".
void lunar_format_short(int dd, int mm, int yy, char *out, size_t sz);

// Helper: number of days in a solar month (handles leap years).
int lunar_solar_days_in_month(int mm, int yy);

// Helper: day of week (0 = Monday, ..., 6 = Sunday) for a solar date.
int lunar_solar_weekday_mon0(int dd, int mm, int yy);

#endif /* LUNAR_H */
