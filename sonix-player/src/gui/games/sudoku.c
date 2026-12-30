#include "sudoku.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"
#include "src/system/device/power.h"

lv_obj_t *sudoku_screen;

#define SUDOKU_DIFF_COUNT 5
#define SUDOKU_MAX_MISTAKES 3
#define SUDOKU_MAX_HINTS 3

static const int DIFF_REMOVED[SUDOKU_DIFF_COUNT] = {30, 38, 46, 53, 58};
static const char *const DIFF_KEYS[SUDOKU_DIFF_COUNT] = {
	"sudoku_diff_easy",
	"sudoku_diff_medium",
	"sudoku_diff_hard",
	"sudoku_diff_expert",
	"sudoku_diff_master",
};

static gui_config_t *sudoku_cfg;
static bool built;
static bool page_visible;
static lv_timer_t *sec_timer;

// Game state
static uint8_t solution[81];
static uint8_t puzzle[81];
static uint8_t board[81];
static bool is_given[81];
static bool is_wrong[81];
static uint16_t notes[81]; // bit (1 << d) for d=1..9

static int difficulty = 1;
static int selected = -1;
static int mistakes = 0;
static int hints_left = SUDOKU_MAX_HINTS;
static int elapsed_sec = 0;
static bool notes_mode = false;
static bool unlimited_mistakes = false; // heart toggle: OFF by default
static bool game_over = false;
static bool game_won = false;

// UI widgets
static lv_obj_t *grid_box;
static lv_obj_t *cell_btns[81];
static lv_obj_t *cell_lbls[81];
static lv_obj_t *heart_btn;
static lv_obj_t *heart_icon;
static lv_obj_t *diff_btn_lbl;
static lv_obj_t *timer_lbl;
static lv_obj_t *mistake_lbl;
static lv_obj_t *notes_btn;
static lv_obj_t *notes_lbl;
static lv_obj_t *hint_lbl;
static lv_obj_t *digit_btns[9];
static lv_obj_t *digit_cnt_lbls[9];
static lv_obj_t *modal_veil;
static lv_obj_t *modal_card;

// ---------------------------------------------------------------------------
// Fast Sudoku generator & unique-solution checker
// ---------------------------------------------------------------------------

static void shuffle_ints(int *arr, int n) {
	for (int i = n - 1; i > 0; i--) {
		int j = rand() % (i + 1);
		int t = arr[i];
		arr[i] = arr[j];
		arr[j] = t;
	}
}

static bool can_place(const uint8_t g[81], int pos, uint8_t val) {
	int r = pos / 9;
	int c = pos % 9;
	for (int i = 0; i < 9; i++) {
		if (g[r * 9 + i] == val || g[i * 9 + c] == val) return false;
	}
	int br = (r / 3) * 3;
	int bc = (c / 3) * 3;
	for (int dr = 0; dr < 3; dr++) {
		for (int dc = 0; dc < 3; dc++) {
			if (g[(br + dr) * 9 + (bc + dc)] == val) return false;
		}
	}
	return true;
}

static bool fill_solved(uint8_t g[81]) {
	int pos = -1;
	for (int i = 0; i < 81; i++) {
		if (g[i] == 0) {
			pos = i;
			break;
		}
	}
	if (pos < 0) return true;
	int digits[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
	shuffle_ints(digits, 9);
	for (int i = 0; i < 9; i++) {
		uint8_t d = (uint8_t)digits[i];
		if (can_place(g, pos, d)) {
			g[pos] = d;
			if (fill_solved(g)) return true;
			g[pos] = 0;
		}
	}
	return false;
}

static int solve_nodes;
static int solve_count;

static void count_solutions(uint8_t g[81]) {
	if (solve_count >= 2 || ++solve_nodes > 4000) return;
	// MRV heuristic: pick empty cell with fewest valid candidates.
	int best_pos = -1;
	int best_cnt = 10;
	int best_mask = 0;
	for (int i = 0; i < 81; i++) {
		if (g[i] != 0) continue;
		int mask = 0;
		int cnt = 0;
		for (int d = 1; d <= 9; d++) {
			if (can_place(g, i, (uint8_t)d)) {
				mask |= (1 << d);
				cnt++;
			}
		}
		if (cnt == 0) return;
		if (cnt < best_cnt) {
			best_cnt = cnt;
			best_pos = i;
			best_mask = mask;
			if (cnt == 1) break;
		}
	}
	if (best_pos < 0) {
		solve_count++;
		return;
	}
	for (int d = 1; d <= 9; d++) {
		if (best_mask & (1 << d)) {
			g[best_pos] = (uint8_t)d;
			count_solutions(g);
			g[best_pos] = 0;
			if (solve_count >= 2) return;
		}
	}
}

static void generate_puzzle(int diff) {
	if (diff < 0) diff = 0;
	if (diff >= SUDOKU_DIFF_COUNT) diff = SUDOKU_DIFF_COUNT - 1;
	difficulty = diff;

	memset(solution, 0, sizeof(solution));
	fill_solved(solution);
	memcpy(puzzle, solution, sizeof(puzzle));

	int order[81];
	for (int i = 0; i < 81; i++) order[i] = i;
	shuffle_ints(order, 81);

	int target = DIFF_REMOVED[diff];
	int removed = 0;
	uint8_t tmp[81];
	for (int i = 0; i < 81 && removed < target; i++) {
		int idx = order[i];
		uint8_t saved = puzzle[idx];
		puzzle[idx] = 0;
		memcpy(tmp, puzzle, sizeof(tmp));
		solve_nodes = 0;
		solve_count = 0;
		count_solutions(tmp);
		if (solve_count == 1) {
			removed++;
		} else {
			puzzle[idx] = saved;
		}
	}

	for (int i = 0; i < 81; i++) {
		board[i] = puzzle[i];
		is_given[i] = (puzzle[i] != 0);
		is_wrong[i] = false;
		notes[i] = 0;
	}
	selected = -1;
	mistakes = 0;
	hints_left = SUDOKU_MAX_HINTS;
	elapsed_sec = 0;
	notes_mode = false;
	game_over = false;
	game_won = false;
}

// ---------------------------------------------------------------------------
// Best time persistence
// ---------------------------------------------------------------------------

static int best_time_get(int diff) {
	char key[24];
	snprintf(key, sizeof(key), "best_%d", diff);
	return (int)config_get_int("sudoku", key, 0);
}

static void best_time_record(int diff, int secs) {
	if (secs <= 0) return;
	int prev = best_time_get(diff);
	if (prev == 0 || secs < prev) {
		char key[24];
		snprintf(key, sizeof(key), "best_%d", diff);
		config_set_int("sudoku", key, secs);
		config_save();
	}
}

static void fmt_time(int secs, char *out, size_t sz) {
	int m = secs / 60;
	int s = secs % 60;
	snprintf(out, sz, "%02d:%02d", m, s);
}

// ---------------------------------------------------------------------------
// UI rendering
// ---------------------------------------------------------------------------

static void format_notes(uint16_t mask, char *out, size_t sz) {
	int len = 0;
	for (int r = 0; r < 3; r++) {
		for (int c = 0; c < 3; c++) {
			int d = r * 3 + c + 1;
			if (len + 1 < (int)sz) {
				out[len++] = (mask & (1 << d)) ? (char)('0' + d) : ' ';
			}
		}
		if (r < 2 && len + 1 < (int)sz) out[len++] = '\n';
	}
	out[len] = '\0';
}

static void refresh_ui(void) {
	if (!built) return;
	const bool dark = theme_is_dark();
	const lv_color_t accent = theme()->accent;
	const lv_color_t bg_cell = theme()->surface;
	const lv_color_t bg_peer = lv_color_mix(accent, bg_cell, dark ? 28 : 22);
	const lv_color_t bg_same = lv_color_mix(accent, bg_cell, dark ? 72 : 52);
	const lv_color_t bg_sel = lv_color_mix(accent, bg_cell, dark ? 115 : 88);
	const lv_color_t bg_err = dark ? lv_color_make(96, 28, 36) : lv_color_make(255, 214, 218);
	const lv_color_t ink_given = theme()->text_primary;
	const lv_color_t ink_user = accent;
	const lv_color_t ink_err = lv_color_make(239, 68, 68);
	const lv_color_t ink_note = theme()->text_secondary;

	int sel_r = selected >= 0 ? selected / 9 : -1;
	int sel_c = selected >= 0 ? selected % 9 : -1;
	int sel_br = sel_r >= 0 ? sel_r / 3 : -1;
	int sel_bc = sel_c >= 0 ? sel_c / 3 : -1;
	uint8_t sel_val = (selected >= 0) ? board[selected] : 0;

	int digit_left[10];
	for (int d = 1; d <= 9; d++) digit_left[d] = 9;

	for (int i = 0; i < 81; i++) {
		if (board[i] >= 1 && board[i] <= 9 && !is_wrong[i]) {
			digit_left[board[i]]--;
		}
		int r = i / 9;
		int c = i % 9;
		bool peer = (selected >= 0) && (r == sel_r || c == sel_c || (r / 3 == sel_br && c / 3 == sel_bc));
		bool same = (sel_val != 0 && board[i] == sel_val && i != selected);

		lv_color_t bg = bg_cell;
		if (i == selected) bg = bg_sel;
		else if (is_wrong[i]) bg = bg_err;
		else if (same) bg = bg_same;
		else if (peer) bg = bg_peer;

		lv_obj_set_style_bg_color(cell_btns[i], bg, 0);

		if (board[i] != 0) {
			char buf[4];
			snprintf(buf, sizeof(buf), "%u", (unsigned)board[i]);
			lv_label_set_text(cell_lbls[i], buf);
			lv_obj_set_style_text_font(cell_lbls[i], &font_ui_18, 0);
			lv_obj_set_style_text_line_space(cell_lbls[i], 0, 0);
			lv_obj_set_style_text_color(cell_lbls[i],
										is_wrong[i] ? ink_err : (is_given[i] ? ink_given : ink_user), 0);
		} else if (notes[i] != 0) {
			char nbuf[16];
			format_notes(notes[i], nbuf, sizeof(nbuf));
			lv_label_set_text(cell_lbls[i], nbuf);
			lv_obj_set_style_text_font(cell_lbls[i], &font_ui_14, 0);
			lv_obj_set_style_text_line_space(cell_lbls[i], -6, 0);
			lv_obj_set_style_text_color(cell_lbls[i], ink_note, 0);
		} else {
			lv_label_set_text(cell_lbls[i], "");
		}
	}

	if (diff_btn_lbl) lv_label_set_text(diff_btn_lbl, tr(DIFF_KEYS[difficulty]));
	if (timer_lbl) {
		char tb[16];
		fmt_time(elapsed_sec, tb, sizeof(tb));
		lv_label_set_text(timer_lbl, tb);
	}
	if (mistake_lbl) {
		char mb[32];
		if (unlimited_mistakes) {
			snprintf(mb, sizeof(mb), "%d/\xE2\x88\x9E", mistakes);
			lv_obj_set_style_text_color(mistake_lbl, theme()->text_secondary, 0);
		} else {
			snprintf(mb, sizeof(mb), "%d/%d", mistakes, SUDOKU_MAX_MISTAKES);
			lv_obj_set_style_text_color(mistake_lbl, mistakes >= 2 ? ink_err : theme()->text_secondary, 0);
		}
		lv_label_set_text(mistake_lbl, mb);
	}
	if (heart_btn && heart_icon) {
		lv_image_set_src(heart_icon, unlimited_mistakes ? &icon_heart_filled : &icon_heart_outline);
		lv_obj_set_style_image_recolor(heart_icon,
									   unlimited_mistakes ? ink_err : theme()->text_secondary, 0);
		lv_obj_set_style_image_recolor_opa(heart_icon, LV_OPA_COVER, 0);
		lv_obj_set_style_bg_color(heart_btn,
								  unlimited_mistakes ? lv_color_mix(ink_err, theme()->surface, 45) : theme()->surface, 0);
		lv_obj_set_style_border_color(heart_btn,
									  unlimited_mistakes ? ink_err : theme()->text_secondary, 0);
		lv_obj_set_style_border_opa(heart_btn, unlimited_mistakes ? LV_OPA_80 : LV_OPA_30, 0);
	}
	if (notes_btn && notes_lbl) {
		lv_obj_set_style_bg_color(notes_btn, notes_mode ? accent : theme()->surface, 0);
		lv_obj_set_style_text_color(notes_lbl, notes_mode ? theme_on_accent() : theme()->text_primary, 0);
	}
	if (hint_lbl) {
		char hb[24];
		snprintf(hb, sizeof(hb), "%s (%d)", tr("sudoku_hint"), hints_left);
		lv_label_set_text(hint_lbl, hb);
	}
	for (int d = 1; d <= 9; d++) {
		bool done = (digit_left[d] <= 0);
		lv_obj_set_style_opa(digit_btns[d - 1], done ? LV_OPA_30 : LV_OPA_COVER, 0);
		if (digit_cnt_lbls[d - 1]) {
			char cb[4];
			snprintf(cb, sizeof(cb), "%d", digit_left[d] > 0 ? digit_left[d] : 0);
			lv_label_set_text(digit_cnt_lbls[d - 1], cb);
		}
	}
}

static bool check_victory(void) {
	for (int i = 0; i < 81; i++) {
		if (board[i] != solution[i]) return false;
	}
	return true;
}

static void close_modal(void) {
	if (modal_veil) {
		lv_obj_set_hidden(modal_veil, true);
	}
}

static void show_diff_modal(void);

static void diff_modal_cb(lv_event_t *e) {
	(void)e;
	show_diff_modal();
}

static void modal_bg_cb(lv_event_t *e) {
	(void)e;
	if (!game_over && !game_won) {
		close_modal();
	}
}

static void pick_diff_cb(lv_event_t *e) {
	int d = (int)(intptr_t)lv_event_get_user_data(e);
	config_set_int("sudoku", "difficulty", d);
	config_save();
	generate_puzzle(d);
	close_modal();
	refresh_ui();
}

static void replay_cb(lv_event_t *e) {
	(void)e;
	generate_puzzle(difficulty);
	close_modal();
	refresh_ui();
}

static void show_end_modal(bool won) {
	if (!modal_veil || !modal_card) return;
	lv_obj_clean(modal_card);

	lv_obj_t *t = lv_label_create(modal_card);
	lv_label_set_text(t, tr(won ? "sudoku_won" : "sudoku_lost"));
	lv_obj_set_style_text_font(t, &font_ui_22_bold, 0);
	lv_obj_set_style_text_color(t, won ? theme()->accent : lv_color_make(239, 68, 68), 0);

	char tb[16], bb[16], msg[96];
	fmt_time(elapsed_sec, tb, sizeof(tb));
	int best = best_time_get(difficulty);
	fmt_time(best > 0 ? best : elapsed_sec, bb, sizeof(bb));
	snprintf(msg, sizeof(msg), "%s\n%s: %s  |  %s: %s",
			 tr(DIFF_KEYS[difficulty]), tr("sudoku_time"), tb, tr("sudoku_best"), bb);
	lv_obj_t *sub = lv_label_create(modal_card);
	lv_label_set_text(sub, msg);
	lv_obj_set_style_text_font(sub, &font_ui_14, 0);
	lv_obj_set_style_text_color(sub, theme()->text_secondary, 0);
	lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);

	lv_obj_t *b1 = lv_btn_create(modal_card);
	lv_obj_set_size(b1, lv_pct(100), 40);
	lv_obj_set_style_radius(b1, 10, 0);
	lv_obj_set_style_bg_color(b1, theme()->accent, 0);
	lv_obj_set_style_shadow_width(b1, 0, 0);
	lv_obj_add_event_cb(b1, replay_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *l1 = lv_label_create(b1);
	lv_label_set_text(l1, tr("sudoku_new"));
	lv_obj_set_style_text_font(l1, &font_ui_16, 0);
	lv_obj_set_style_text_color(l1, theme_on_accent(), 0);
	lv_obj_center(l1);

	lv_obj_t *b2 = lv_btn_create(modal_card);
	lv_obj_set_size(b2, lv_pct(100), 38);
	lv_obj_set_style_radius(b2, 10, 0);
	lv_obj_set_style_bg_color(b2, theme()->surface_pressed, 0);
	lv_obj_set_style_shadow_width(b2, 0, 0);
	lv_obj_add_event_cb(b2, diff_modal_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *l2 = lv_label_create(b2);
	lv_label_set_text(l2, tr("sudoku_choose_diff"));
	lv_obj_set_style_text_font(l2, &font_ui_14, 0);
	lv_obj_set_style_text_color(l2, theme()->text_primary, 0);
	lv_obj_center(l2);

	lv_obj_set_hidden(modal_veil, false);
	lv_obj_move_foreground(modal_veil);
}

static void show_diff_modal(void) {
	if (!modal_veil || !modal_card) return;
	lv_obj_clean(modal_card);

	lv_obj_t *t = lv_label_create(modal_card);
	lv_label_set_text(t, tr("sudoku_choose_diff"));
	lv_obj_set_style_text_font(t, &font_ui_18, 0);
	lv_obj_set_style_text_color(t, theme()->text_primary, 0);

	for (int d = 0; d < SUDOKU_DIFF_COUNT; d++) {
		lv_obj_t *row = lv_btn_create(modal_card);
		lv_obj_set_size(row, lv_pct(100), 40);
		lv_obj_set_style_radius(row, 10, 0);
		lv_obj_set_style_bg_color(row, d == difficulty ? theme()->accent : theme()->surface_pressed, 0);
		lv_obj_set_style_shadow_width(row, 0, 0);
		lv_obj_set_style_pad_hor(row, 14, 0);
		lv_obj_add_event_cb(row, pick_diff_cb, LV_EVENT_CLICKED, (void *)(intptr_t)d);

		lv_obj_t *nl = lv_label_create(row);
		lv_label_set_text(nl, tr(DIFF_KEYS[d]));
		lv_obj_set_style_text_font(nl, &font_ui_16, 0);
		lv_obj_set_style_text_color(nl, d == difficulty ? theme_on_accent() : theme()->text_primary, 0);
		lv_obj_align(nl, LV_ALIGN_LEFT_MID, 0, 0);

		int bt = best_time_get(d);
		char bstr[16] = "--:--";
		if (bt > 0) fmt_time(bt, bstr, sizeof(bstr));
		lv_obj_t *bl = lv_label_create(row);
		lv_label_set_text(bl, bstr);
		lv_obj_set_style_text_font(bl, &font_ui_14, 0);
		lv_obj_set_style_text_color(bl, d == difficulty ? theme_on_accent() : theme()->text_secondary, 0);
		lv_obj_align(bl, LV_ALIGN_RIGHT_MID, 0, 0);
	}

	lv_obj_set_hidden(modal_veil, false);
	lv_obj_move_foreground(modal_veil);
}

// ---------------------------------------------------------------------------
// Input handlers
// ---------------------------------------------------------------------------

static void cell_click_cb(lv_event_t *e) {
	if (game_over || game_won) return;
	selected = (int)(intptr_t)lv_event_get_user_data(e);
	refresh_ui();
}

static void digit_click_cb(lv_event_t *e) {
	if (game_over || game_won || selected < 0 || is_given[selected]) return;
	int d = (int)(intptr_t)lv_event_get_user_data(e);
	if (notes_mode) {
		board[selected] = 0;
		is_wrong[selected] = false;
		notes[selected] ^= (uint16_t)(1 << d);
		refresh_ui();
		return;
	}
	notes[selected] = 0;
	board[selected] = (uint8_t)d;
	if (board[selected] != solution[selected]) {
		is_wrong[selected] = true;
		mistakes++;
		if (!unlimited_mistakes && mistakes >= SUDOKU_MAX_MISTAKES) {
			game_over = true;
			refresh_ui();
			show_end_modal(false);
			return;
		}
	} else {
		is_wrong[selected] = false;
		// Clear matching pencil notes in peers.
		int r = selected / 9, c = selected % 9;
		int br = (r / 3) * 3, bc = (c / 3) * 3;
		for (int i = 0; i < 9; i++) {
			notes[r * 9 + i] &= (uint16_t)~(1 << d);
			notes[i * 9 + c] &= (uint16_t)~(1 << d);
		}
		for (int dr = 0; dr < 3; dr++) {
			for (int dc = 0; dc < 3; dc++) {
				notes[(br + dr) * 9 + (bc + dc)] &= (uint16_t)~(1 << d);
			}
		}
		if (check_victory()) {
			game_won = true;
			best_time_record(difficulty, elapsed_sec);
			refresh_ui();
			show_end_modal(true);
			return;
		}
	}
	refresh_ui();
}

static void heart_toggle_cb(lv_event_t *e) {
	(void)e;
	unlimited_mistakes = !unlimited_mistakes;
	refresh_ui();
}

static void notes_toggle_cb(lv_event_t *e) {
	(void)e;
	notes_mode = !notes_mode;
	refresh_ui();
}

static void erase_click_cb(lv_event_t *e) {
	(void)e;
	if (game_over || game_won || selected < 0 || is_given[selected]) return;
	board[selected] = 0;
	is_wrong[selected] = false;
	notes[selected] = 0;
	refresh_ui();
}

static void hint_click_cb(lv_event_t *e) {
	(void)e;
	if (game_over || game_won || hints_left <= 0) return;
	int target = selected;
	if (target < 0 || board[target] == solution[target]) {
		target = -1;
		for (int i = 0; i < 81; i++) {
			if (board[i] != solution[i]) {
				target = i;
				break;
			}
		}
	}
	if (target < 0) return;
	selected = target;
	board[target] = solution[target];
	is_wrong[target] = false;
	notes[target] = 0;
	hints_left--;
	if (check_victory()) {
		game_won = true;
		best_time_record(difficulty, elapsed_sec);
		refresh_ui();
		show_end_modal(true);
		return;
	}
	refresh_ui();
}

static void new_click_cb(lv_event_t *e) {
	(void)e;
	show_diff_modal();
}

static void sec_timer_cb(lv_timer_t *t) {
	(void)t;
	if (!page_visible || game_over || game_won) return;
	if (modal_veil && !lv_obj_is_hidden(modal_veil)) return;
	elapsed_sec++;
	if (timer_lbl) {
		char tb[16];
		fmt_time(elapsed_sec, tb, sizeof(tb));
		lv_label_set_text(timer_lbl, tb);
	}
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	page_visible = true;
	refresh_ui();
}

static void screen_unloaded_cb(lv_event_t *e) {
	(void)e;
	page_visible = false;
}

static void theme_cb(void) {
	if (!built) return;
	lv_obj_set_style_bg_color(grid_box, theme()->text_secondary, 0);
	lv_obj_set_style_bg_color(modal_card, theme()->panel, 0);
	refresh_ui();
}

// ---------------------------------------------------------------------------
// Screen builder
// ---------------------------------------------------------------------------

static void build_sudoku(void) {
	if (built || !sudoku_cfg) return;
	const int sw = sudoku_cfg->screen_width;
	const int sh = sudoku_cfg->screen_height;
	const bool compact = (sw < 360);

	lv_obj_add_style(sudoku_screen, &theme_style_screen, 0);
	lv_obj_set_scrollable(sudoku_screen, false);

	// Title + compact status strip right below topbar
	lv_obj_t *title = settingsrow_title(sudoku_screen, sudoku_cfg, "sudoku");
	settingsrow_title_corner_slots(title, sudoku_cfg, 0);
	lv_obj_set_style_text_font(title, compact ? &font_ui_20 : &font_ui_24, 0);

	// Top-right cluster: heart toggle (unlimited mistakes, OFF by default) + difficulty pill
	lv_obj_t *top_controls = lv_obj_create(sudoku_screen);
	lv_obj_remove_style_all(top_controls);
	lv_obj_set_size(top_controls, LV_SIZE_CONTENT, 30);
	lv_obj_set_flex_flow(top_controls, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(top_controls, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_column(top_controls, 6, 0);
	lv_obj_set_scrollable(top_controls, false);
	lv_obj_align(top_controls, LV_ALIGN_TOP_RIGHT, -sudoku_cfg->padding,
				 sudoku_cfg->top_bar_height + sudoku_cfg->padding + 4);

	heart_btn = lv_btn_create(top_controls);
	lv_obj_set_size(heart_btn, 30, 30);
	lv_obj_set_style_radius(heart_btn, 15, 0);
	lv_obj_set_style_pad_all(heart_btn, 0, 0);
	lv_obj_set_style_bg_color(heart_btn, theme()->surface, 0);
	lv_obj_set_style_bg_opa(heart_btn, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(heart_btn, 1, 0);
	lv_obj_set_style_border_color(heart_btn, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(heart_btn, LV_OPA_30, 0);
	lv_obj_set_style_shadow_width(heart_btn, 0, 0);
	lv_obj_add_event_cb(heart_btn, heart_toggle_cb, LV_EVENT_CLICKED, NULL);
	heart_icon = lv_image_create(heart_btn);
	lv_image_set_src(heart_icon, &icon_heart_outline);
	theme_icon_fit_scale(heart_icon, &icon_heart_outline, 16);
	lv_obj_center(heart_icon);

	lv_obj_t *diff_btn = lv_btn_create(top_controls);
	lv_obj_set_size(diff_btn, LV_SIZE_CONTENT, 30);
	lv_obj_set_style_radius(diff_btn, 15, 0);
	lv_obj_set_style_pad_hor(diff_btn, 12, 0);
	lv_obj_set_style_bg_color(diff_btn, theme()->surface, 0);
	lv_obj_set_style_border_width(diff_btn, 1, 0);
	lv_obj_set_style_border_color(diff_btn, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(diff_btn, LV_OPA_30, 0);
	lv_obj_set_style_shadow_width(diff_btn, 0, 0);
	lv_obj_add_event_cb(diff_btn, new_click_cb, LV_EVENT_CLICKED, NULL);
	diff_btn_lbl = lv_label_create(diff_btn);
	lv_obj_set_style_text_font(diff_btn_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(diff_btn_lbl, theme()->text_primary, 0);
	lv_obj_center(diff_btn_lbl);

	int status_y = sudoku_cfg->top_bar_height + sudoku_cfg->padding + 38;
	timer_lbl = lv_label_create(sudoku_screen);
	lv_obj_set_style_text_font(timer_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(timer_lbl, theme()->text_secondary, 0);
	lv_obj_set_pos(timer_lbl, sudoku_cfg->padding + 4, status_y);

	mistake_lbl = lv_label_create(sudoku_screen);
	lv_obj_set_style_text_font(mistake_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(mistake_lbl, theme()->text_secondary, 0);
	lv_obj_align(mistake_lbl, LV_ALIGN_TOP_RIGHT, -sudoku_cfg->padding - 4, status_y);

	// 9x9 Grid sizing
	int grid_top = status_y + 22;
	int bottom_controls_h = compact ? 92 : 108;
	int avail_w = sw - 16;
	int avail_h = sh - grid_top - bottom_controls_h - 8;
	int avail = avail_w < avail_h ? avail_w : avail_h;
	// 8 thin/thick gaps: 4px outer border, 6x 1px inner, 2x 2px box = 14px total
	int cell_sz = (avail - 14) / 9;
	if (cell_sz > 42) cell_sz = 42;
	if (cell_sz < 20) cell_sz = 20;
	int grid_sz = cell_sz * 9 + 14;

	grid_box = lv_obj_create(sudoku_screen);
	lv_obj_remove_style_all(grid_box);
	lv_obj_set_size(grid_box, grid_sz, grid_sz);
	lv_obj_align(grid_box, LV_ALIGN_TOP_MID, 0, grid_top);
	lv_obj_set_style_bg_color(grid_box, theme()->text_secondary, 0);
	lv_obj_set_style_bg_opa(grid_box, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(grid_box, 6, 0);
	lv_obj_set_scrollable(grid_box, false);

	for (int r = 0; r < 9; r++) {
		for (int c = 0; c < 9; c++) {
			int i = r * 9 + c;
			int px = 2 + c * cell_sz + c + (c / 3);
			int py = 2 + r * cell_sz + r + (r / 3);

			lv_obj_t *btn = lv_btn_create(grid_box);
			lv_obj_remove_style_all(btn);
			lv_obj_set_size(btn, cell_sz, cell_sz);
			lv_obj_set_pos(btn, px, py);
			lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
			lv_obj_add_event_cb(btn, cell_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

			lv_obj_t *lbl = lv_label_create(btn);
			lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
			lv_obj_center(lbl);
			cell_btns[i] = btn;
			cell_lbls[i] = lbl;
		}
	}

	// Bottom toolbar Row 1: Notes, Erase, Hint, New
	int tools_y = grid_top + grid_sz + 8;
	int tool_w = (sw - 16 - 3 * 6) / 4;
	int tool_h = 34;

	notes_btn = lv_btn_create(sudoku_screen);
	lv_obj_remove_style_all(notes_btn);
	lv_obj_set_size(notes_btn, tool_w, tool_h);
	lv_obj_set_pos(notes_btn, 8, tools_y);
	lv_obj_set_style_radius(notes_btn, 8, 0);
	lv_obj_set_style_bg_opa(notes_btn, LV_OPA_COVER, 0);
	lv_obj_add_event_cb(notes_btn, notes_toggle_cb, LV_EVENT_CLICKED, NULL);
	notes_lbl = lv_label_create(notes_btn);
	lv_label_set_text(notes_lbl, tr("sudoku_notes"));
	lv_obj_set_style_text_font(notes_lbl, &font_ui_14, 0);
	lv_obj_center(notes_lbl);

	lv_obj_t *erase_btn = lv_btn_create(sudoku_screen);
	lv_obj_remove_style_all(erase_btn);
	lv_obj_set_size(erase_btn, tool_w, tool_h);
	lv_obj_set_pos(erase_btn, 8 + tool_w + 6, tools_y);
	lv_obj_set_style_radius(erase_btn, 8, 0);
	lv_obj_set_style_bg_color(erase_btn, theme()->surface, 0);
	lv_obj_set_style_bg_opa(erase_btn, LV_OPA_COVER, 0);
	lv_obj_add_event_cb(erase_btn, erase_click_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *el = lv_label_create(erase_btn);
	lv_label_set_text(el, tr("sudoku_erase"));
	lv_obj_set_style_text_font(el, &font_ui_14, 0);
	lv_obj_set_style_text_color(el, theme()->text_primary, 0);
	lv_obj_center(el);

	lv_obj_t *hint_btn = lv_btn_create(sudoku_screen);
	lv_obj_remove_style_all(hint_btn);
	lv_obj_set_size(hint_btn, tool_w, tool_h);
	lv_obj_set_pos(hint_btn, 8 + 2 * (tool_w + 6), tools_y);
	lv_obj_set_style_radius(hint_btn, 8, 0);
	lv_obj_set_style_bg_color(hint_btn, theme()->surface, 0);
	lv_obj_set_style_bg_opa(hint_btn, LV_OPA_COVER, 0);
	lv_obj_add_event_cb(hint_btn, hint_click_cb, LV_EVENT_CLICKED, NULL);
	hint_lbl = lv_label_create(hint_btn);
	lv_obj_set_style_text_font(hint_lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(hint_lbl, theme()->text_primary, 0);
	lv_obj_center(hint_lbl);

	lv_obj_t *new_btn = lv_btn_create(sudoku_screen);
	lv_obj_remove_style_all(new_btn);
	lv_obj_set_size(new_btn, tool_w, tool_h);
	lv_obj_set_pos(new_btn, 8 + 3 * (tool_w + 6), tools_y);
	lv_obj_set_style_radius(new_btn, 8, 0);
	lv_obj_set_style_bg_color(new_btn, theme()->surface, 0);
	lv_obj_set_style_bg_opa(new_btn, LV_OPA_COVER, 0);
	lv_obj_add_event_cb(new_btn, new_click_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *nl = lv_label_create(new_btn);
	lv_label_set_text(nl, tr("sudoku_new"));
	lv_obj_set_style_text_font(nl, &font_ui_14, 0);
	lv_obj_set_style_text_color(nl, theme()->accent, 0);
	lv_obj_center(nl);

	// Bottom toolbar Row 2: Digits 1..9
	int digits_y = tools_y + tool_h + 6;
	int dig_gap = 2;
	int dig_w = (sw - 12 - 8 * dig_gap) / 9;
	int dig_h = sh - digits_y - 6;
	if (dig_h > 50) dig_h = 50;
	if (dig_h < 34) dig_h = 34;
	int dig_x0 = (sw - (9 * dig_w + 8 * dig_gap)) / 2;

	for (int d = 1; d <= 9; d++) {
		lv_obj_t *db = lv_btn_create(sudoku_screen);
		lv_obj_remove_style_all(db);
		lv_obj_set_size(db, dig_w, dig_h);
		lv_obj_set_pos(db, dig_x0 + (d - 1) * (dig_w + dig_gap), digits_y);
		lv_obj_set_style_radius(db, 8, 0);
		lv_obj_set_style_bg_color(db, theme()->surface, 0);
		lv_obj_set_style_bg_opa(db, LV_OPA_COVER, 0);
		lv_obj_add_event_cb(db, digit_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)d);

		lv_obj_t *dl = lv_label_create(db);
		char b[4];
		snprintf(b, sizeof(b), "%d", d);
		lv_label_set_text(dl, b);
		lv_obj_set_style_text_font(dl, &font_ui_18, 0);
		lv_obj_set_style_text_color(dl, theme()->text_primary, 0);
		lv_obj_align(dl, LV_ALIGN_CENTER, 0, -5);

		lv_obj_t *cl = lv_label_create(db);
		lv_obj_set_style_text_font(cl, &font_ui_14, 0);
		lv_obj_set_style_text_color(cl, theme()->text_secondary, 0);
		lv_obj_set_style_opa(cl, LV_OPA_70, 0);
		lv_obj_align(cl, LV_ALIGN_BOTTOM_MID, 0, -1);

		digit_btns[d - 1] = db;
		digit_cnt_lbls[d - 1] = cl;
	}

	// Shared modal veil for difficulty picker & victory/game-over
	modal_veil = lv_obj_create(sudoku_screen);
	lv_obj_remove_style_all(modal_veil);
	lv_obj_set_size(modal_veil, sw, sh);
	lv_obj_set_pos(modal_veil, 0, 0);
	lv_obj_set_style_bg_color(modal_veil, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(modal_veil, LV_OPA_70, 0);
	lv_obj_set_clickable(modal_veil, true);
	lv_obj_set_hidden(modal_veil, true);
	lv_obj_add_event_cb(modal_veil, modal_bg_cb, LV_EVENT_CLICKED, NULL);

	modal_card = lv_obj_create(modal_veil);
	lv_obj_set_width(modal_card, sw - 40);
	lv_obj_set_height(modal_card, LV_SIZE_CONTENT);
	lv_obj_set_style_radius(modal_card, 16, 0);
	lv_obj_set_style_bg_color(modal_card, theme()->panel, 0);
	lv_obj_set_style_bg_opa(modal_card, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(modal_card, 1, 0);
	lv_obj_set_style_border_color(modal_card, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(modal_card, LV_OPA_30, 0);
	lv_obj_set_style_pad_all(modal_card, 16, 0);
	lv_obj_set_flex_flow(modal_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(modal_card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_row(modal_card, 8, 0);
	lv_obj_set_scrollable(modal_card, false);
	lv_obj_center(modal_card);

	lv_obj_add_event_cb(sudoku_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(sudoku_screen, screen_unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
	theme_register_refresh(theme_cb);

	sec_timer = lv_timer_create(sec_timer_cb, 1000, NULL);
	if (sec_timer) power_pause_in_standby(sec_timer);

	built = true;
}

void sudoku_init(gui_config_t *cfg) {
	sudoku_cfg = cfg;
	sudoku_screen = lv_obj_create(NULL);
	switcher_attach_back_gesture(sudoku_screen);
}

void sudoku_open(void) {
	if (!sudoku_cfg) return;
	if (!built) {
		srand((unsigned)time(NULL) ^ (unsigned)lv_tick_get());
		build_sudoku();
		difficulty = (int)config_get_int("sudoku", "difficulty", 1);
		generate_puzzle(difficulty);
	}
	refresh_ui();
	switch_screen(sudoku_screen);
}
