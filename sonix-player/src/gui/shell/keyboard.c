#include "keyboard.h"

#include "src/gui/shell/popover.h"
#include "src/system/input/kblayout.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"

#include <string.h>

// ---------------------------------------------------------------------------
// The keyboard, built by hand out of real buttons: the stock LVGL keyboard
// could neither carry icon keys nor follow the theme. Shift and the accept
// key wear the accent; 123 swaps the letter caps for digits and symbols.
//
// One instance per page that needs one. The only per-page differences are the
// textarea being typed into and what the accent key does.
// ---------------------------------------------------------------------------

#define KB_MAX_KEYS KB_LAYOUT_MAX_KEYS

// A letter key's event user data is the instance and the index packed
// together, because LVGL gives a callback exactly one pointer. One set per
// keyboard, living inside the instance.
//
// They must belong to the instance and not to a shared table: several keyboards
// exist at once (Wi-Fi password, MSEB preset name, EQ preset name, search,
// playlist name), and a shared slot would let one keyboard's keys type into
// another's field.
typedef struct {
	struct keyboard_s *kb;
	int index;
} key_ref_t;

// The symbol page. Kept here and not in the layout table because it does not
// change with the alphabet: the digits and the punctuation are the same
// whether the letters around them are Latin or Cyrillic, which is how a phone
// behaves too. Three rows, so it drops into the same three rows the letters
// use.
static const char *const KB_SYM_ROWS[KB_LAYOUT_ROWS] = {
	"1234567890",
	"-_\'!?()&@",
	".,:;\"+%",
};

// The second symbol page, behind shift: the ASCII punctuation the first one
// has no room for, with the commonest marks repeated so the rows keep their
// length.
static const char *const KB_SYM2_ROWS[KB_LAYOUT_ROWS] = {
	"[]{}#$*=^~",
	"/\\|<>`_-+",
	".,?!\'\"%",
};

// ---------------------------------------------------------------------------
// T9: the nine-key phone keypad, multitap. Repeated taps on the same key walk
// its cycle by replacing the last character, and the character commits after a
// short pause (or when a different key is tapped).
//
// Two modes, switched by the "123"/"abc" key that always sits first on the
// bottom row: letters (keys 2-9 carry only letters, 1 carries punctuation) and
// numbers, laid out like the letters -- 123 / 456 / 789 -- each with its share
// of the QWERTY symbols at the tail of its cycle, and the 0 after the 9. Space
// exists in both modes; in number mode shift turns to the second symbol set.
// ---------------------------------------------------------------------------
#define KB_T9_KEYS KB_LAYOUT_T9_KEYS
#define KB_T9_COMMIT_MS 800

// The shortest key row that still carries the number-mode caps on two lines
// (the digit over its share of symbols): two lines of the T9 label font and a
// little air. Anything shorter -- the 26 px rows of the compact tray -- gets
// one line instead, because a two-line cap there hangs out of the key above
// and below.
#define KB_T9_CAPS_TWO_LINE_MIN_H 44

// Number mode: the digit first, then the sixteen symbols of the first QWERTY
// symbol page shared out at the tail of each cycle (.,:; -_ '" !? () &@ + %),
// none left out.
static const char *const KB_T9_NUM[KB_T9_KEYS] = {
	"1.,:;", "2-_", "3'\"", "4!?", "5()", "6&@", "7+", "8%", "90",
};

// Number mode with shift: the same digits over the second symbol page's
// sixteen marks.
static const char *const KB_T9_NUM2[KB_T9_KEYS] = {
	"1[]", "2{}", "3#$", "4*=", "5^~", "6/\\", "7|", "8<>", "90`",
};

struct keyboard_s {
	lv_obj_t *tray;
	lv_obj_t *field;

	int width;
	int height;

	// The height of one key row in the tray: the caps have to fit it. The
	// number-mode T9 caps choose one or two lines by it (see
	// KB_T9_CAPS_TWO_LINE_MIN_H).
	int row_h;

	// The width the mode and accept keys were made at: what
	// keyboard_fit_accept_text() must not go below, so a page which asks for
	// the fit never ends up with a narrower "ok" than the one it had.
	int wide_key_w;

	const lv_image_dsc_t *accept_icon;
	lv_obj_t *accept_glyph;
	lv_obj_t *t9_accept_glyph;

	// The two panels inside the tray: only one is visible, per
	// [other] keyboard_t9 (see keyboard_refresh_type).
	lv_obj_t *qwerty;
	lv_obj_t *t9;

	// The letter keys, and where each one sits on the panel now. There are as
	// many as the widest alphabet needs; the ones a narrower one does not use
	// are hidden rather than destroyed, and change rows when the layout does.
	lv_obj_t *rows[KB_LAYOUT_ROWS];
	lv_obj_t *letter_btn[KB_MAX_KEYS];
	lv_obj_t *letter_label[KB_MAX_KEYS];
	uint8_t key_row[KB_MAX_KEYS];
	uint8_t key_col[KB_MAX_KEYS];
	int key_count;
	lv_obj_t *delete_btn;

	// The alphabet this keyboard is typing in. It opens in the default one and
	// goes back to it at every reset; the "123" key's long press moves it to
	// another of the ones in use, for this keyboard alone.
	kblayout_t layout;

	lv_obj_t *shift_btn;
	lv_obj_t *shift_icon;
	lv_obj_t *mode_label; // "123" / "abc"
	lv_obj_t *accept_btn;

	// The T9 panel: the nine letter keys, its own shift and accept keys (the
	// theme repaints both), and the multitap state.
	lv_obj_t *t9_label[KB_T9_KEYS];
	lv_obj_t *t9_mode_label;  // the mode-switch key: "123" / "abc"
	lv_obj_t *t9_shift_btn;
	lv_obj_t *t9_shift_icon;
	lv_obj_t *t9_accept_btn;
	key_ref_t t9_refs[KB_T9_KEYS];
	int t9_last_key; // -1 = no pending character
	int t9_tap;		 // position in the key's cycle
	lv_timer_t *t9_timer; // the pause that commits the character
	bool t9_numbers;	  // T9 mode: false = letters, true = numbers

	// The bubble that pops above the key under the finger, the way a phone
	// keyboard shows what is being typed while the key itself is covered.
	lv_obj_t *preview;
	lv_obj_t *preview_label;
	lv_obj_t *host; // what the bubble is positioned within

	// The strip of accented letters a held key opens (kblayout_variant), and
	// which of them the finger is on. `variant_key` is the cap the strip was
	// opened for; `variant_swallow` eats the click that ends the hold, since
	// the letter is written on release instead.
	lv_obj_t *variants;
	lv_obj_t *variant_cell[KB_LAYOUT_MAX_VARIANTS];
	lv_obj_t *variant_label[KB_LAYOUT_MAX_VARIANTS];
	char variant_key[8];
	lv_obj_t *variant_btn;
	int variant_count;
	int variant_sel; // -1 while the strip is closed
	bool variant_swallow;

	bool mode_long_pressed; // the "123" key opened the layout menu; eat its click
	bool shift;
	bool caps; // set by a shift double-tap: upper case until shift is pressed again
	uint32_t shift_tap_ms; // last shift tap, to recognise the double
	bool symbols;
	bool symbols2;	  // the second symbol page, in the QWERTY panel and on the keypad
	bool telex_raw;	  // Vietnamese Telex undo active for the current word

	key_ref_t refs[KB_MAX_KEYS];

	struct keyboard_s *next; // the chain below
};

// Every live keyboard, chained, so one theme-refresh callback can repaint them
// all (theme_register_refresh carries no user pointer). A list rather than an
// array: there is no number of keyboards at which silently dropping one is the
// right answer.
static keyboard_t *kb_list;
static bool refresh_registered;

// Every textarea whose caret has been styled. The colour is the accent, and
// the accent changes at runtime (Appearance > Accent colour), so the fields
// have to be reachable when it does -- LVGL repaints styles it owns, but this
// caret is a set of local style properties on each field.
#define KB_MAX_CARETS 12
static lv_obj_t *caret_fields[KB_MAX_CARETS];
static int caret_field_count;

static void kb_refresh_theme(void);

static void kb_register_refresh(void) {
	if (!refresh_registered) {
		refresh_registered = true;
		theme_register_refresh(kb_refresh_theme);
	}
}

static bool kb_is_flat(void) {
	return config_get_int("other", "keyboard_flat", 1) != 0;
}

// The tray the keys sit on. In the light theme both the page and the cards are
// near-white, so keys built straight out of those styles would be white on
// white -- they have to sit on something darker. In flat-key mode the tray only
// shows through as the hairline grid between square tiles, so OLED draws a dark
// RGB565-clean divider and custom/warm palettes use their own panel ground.
static lv_color_t kb_tray_color(bool flat) {
	if (theme_is_oled()) {
		return flat ? lv_color_make(32, 32, 32) : theme()->screen_bg;
	}
	if (theme_is_liquid_glass()) {
		return theme()->panel; // the dark glass ground, drawn semi-transparent
	}
	if (flat && (theme_is_amber_on_black() || theme_get_kind() == THEME_KIND_CUSTOM)) {
		if (!lv_color_eq(theme()->panel, theme()->surface)) {
			return theme()->panel;
		}
	}
	return theme()->dark ? lv_color_make(22, 22, 22) : lv_color_make(206, 209, 216);
}

// The tray is a solid sheet in every theme but Liquid Glass, where it is a
// pane of the same dark glass as the bars, letting the blurred sleeve behind
// the page show through it.
static lv_opa_t kb_tray_opa(void) {
	return theme_is_liquid_glass() ? LV_OPA_80 : LV_OPA_COVER;
}

// How many keys a row of the panel carries now, and what the one at `col`
// says. The symbol page and the alphabets are asked in the same shape, so
// everything above them treats a key as a place on a grid rather than as a
// letter.
static int kb_row_len(const keyboard_t *kb, int row) {
	if (row < 0 || row >= KB_LAYOUT_ROWS) {
		return 0;
	}
	return kb->symbols ? (int)strlen((kb->symbols2 ? KB_SYM2_ROWS : KB_SYM_ROWS)[row])
					   : kblayout_row_len(kb->layout, row);
}

static const char *kb_key_text(const keyboard_t *kb, int row, int col) {
	if (row < 0 || row >= KB_LAYOUT_ROWS || col < 0 || col >= kb_row_len(kb, row)) {
		return "";
	}
	if (kb->symbols) {
		static char one[2];
		one[0] = (kb->symbols2 ? KB_SYM2_ROWS : KB_SYM_ROWS)[row][col];
		one[1] = '\0';
		return one;
	}
	return kblayout_letter(kb->layout, row, col, kb->shift);
}

static void kb_refresh_caps(keyboard_t *kb); // just below, once the keys are placed

// One step of a keypad key's cycle, and how many steps it has. The number page
// is the same everywhere and stays a plain byte table; the letters come from
// the alphabet in use, which may be Cyrillic and so cannot be indexed by byte.
static int kb_t9_len(const keyboard_t *kb, int key) {
	if (key < 0 || key >= KB_T9_KEYS) {
		return 0;
	}
	return kb->t9_numbers ? (int)strlen((kb->symbols2 ? KB_T9_NUM2 : KB_T9_NUM)[key])
						  : kblayout_t9_len(kb->layout, key);
}

static const char *kb_t9_step(const keyboard_t *kb, int key, int tap) {
	if (kb->t9_numbers) {
		static char one[2];
		one[0] = (kb->symbols2 ? KB_T9_NUM2 : KB_T9_NUM)[key][tap];
		one[1] = '\0';
		return one;
	}
	return kblayout_t9_letter(kb->layout, key, tap, kb->shift);
}

// Puts every key into the row the current panel wants it in, and hides the
// ones this alphabet does not need.
//
// The keys are re-parented rather than rebuilt: a change of layout or a tap on
// "123" would otherwise destroy and recreate thirty buttons, and destroying a
// widget while a finger is on it is how a keyboard crashes.
static void kb_apply_layout(keyboard_t *kb) {
	if (!kb->rows[0]) {
		return;
	}

	int index = 0;
	for (int row = 0; row < KB_LAYOUT_ROWS; row++) {
		int len = kb_row_len(kb, row);
		for (int col = 0; col < len && index < KB_MAX_KEYS; col++, index++) {
			kb->key_row[index] = (uint8_t)row;
			kb->key_col[index] = (uint8_t)col;
			// set_parent appends, so working through the rows in order is what
			// puts the letters in the right order inside each of them.
			lv_obj_set_parent(kb->letter_btn[index], kb->rows[row]);
			lv_obj_set_hidden(kb->letter_btn[index], false);
		}
	}
	kb->key_count = index;

	for (int i = index; i < KB_MAX_KEYS; i++) {
		lv_obj_set_hidden(kb->letter_btn[i], true);
	}

	// Shift and Backspace bracket row 2 regardless of layout re-parenting.
	lv_obj_move_to_index(kb->shift_btn, 0);
	if (kb->delete_btn) {
		lv_obj_set_parent(kb->delete_btn, kb->rows[2]);
		lv_obj_move_to_index(kb->delete_btn, -1);
	}

	kb_refresh_caps(kb);
}

// ---------------------------------------------------------------------------
// Choosing an alphabet from the "123" key
//
// A long press offers the other layouts in use. The choice is this keyboard's
// alone and lasts until it is reset, which every page does when it opens one:
// a Cyrillic search does not leave the playlist naming field in Cyrillic.
// ---------------------------------------------------------------------------

// One popover is open at a time, so one set of these is enough.
static struct {
	keyboard_t *kb;
	kblayout_t layout;
} layout_choices[KB_LAYOUT_COUNT];

static void kb_layout_pick(void *user) {
	int i = (int)(intptr_t)user;
	if (i < 0 || i >= KB_LAYOUT_COUNT || !layout_choices[i].kb) {
		return;
	}
	keyboard_t *kb = layout_choices[i].kb;
	kb->layout = layout_choices[i].layout;
	kb->symbols = false;	 // the letters are the point of the choice
	kb->symbols2 = false;
	kb->t9_numbers = false;	 // and the same on the keypad
	kb->t9_last_key = -1;
	kb_apply_layout(kb); // repaints both panels' caps
}

// The page carrying this keyboard has been left.
static void kb_screen_left_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb || kb->layout == kblayout_default()) {
		return;
	}
	kb->layout = kblayout_default();
	kb->symbols = false;
	kb->symbols2 = false;
	kb_apply_layout(kb);
}

static void kb_globe_toggle_type(void *user) {
	(void)user;
	bool t9 = config_get_int("other", "keyboard_t9", 0) != 0;
	config_set_int("other", "keyboard_t9", t9 ? 0 : 1);
	config_save();
	keyboard_refresh_type();
}

static void kb_globe_toggle_style(void *user) {
	(void)user;
	bool flat = kb_is_flat();
	config_set_int("other", "keyboard_flat", flat ? 0 : 1);
	config_save();
	keyboard_refresh_style();
}

static void kb_globe_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb) {
		return;
	}
	popover_item_t items[12];
	int count = 0;

	bool is_t9 = config_get_int("other", "keyboard_t9", 0) != 0;
	bool is_flat = kb_is_flat();

	static char type_lbl[64];
	static char style_lbl[64];
	snprintf(type_lbl, sizeof(type_lbl), "%s: %s", tr("kb_globe_type"), is_t9 ? "T9" : "QWERTY");
	snprintf(style_lbl, sizeof(style_lbl), "%s: %s", tr("kb_globe_style"),
			 is_flat ? tr("kb_style_flat") : tr("kb_style_rounded"));

	items[count].label = type_lbl;
	items[count].action = kb_globe_toggle_type;
	items[count].user = kb;
	items[count].checked = false;
	items[count].verbatim = true;
	count++;

	items[count].label = style_lbl;
	items[count].action = kb_globe_toggle_style;
	items[count].user = kb;
	items[count].checked = false;
	items[count].verbatim = true;
	count++;

	// Add all in-use layouts first, then popular global layouts (incl. JA/KO/VI/EN)
	// up to popover_show()'s 12-item capacity so every user can switch instantly.
	bool seen[KB_LAYOUT_COUNT] = {false};
	for (int i = 0; i < kblayout_in_use_count() && count < 12; i++) {
		kblayout_t layout = kblayout_in_use_at(i);
		if (layout < 0 || layout >= KB_LAYOUT_COUNT || seen[layout]) continue;
		seen[layout] = true;
		layout_choices[count - 2].kb = kb;
		layout_choices[count - 2].layout = layout;
		items[count].label = kblayout_name(layout);
		items[count].action = kb_layout_pick;
		items[count].user = (void *)(intptr_t)(count - 2);
		items[count].checked = (layout == kb->layout);
		items[count].verbatim = true;
		count++;
	}
	static const kblayout_t QUICK_LANGS[] = {
		KB_LAYOUT_ENGLISH, KB_LAYOUT_VIETNAMESE, KB_LAYOUT_JAPANESE, KB_LAYOUT_KOREAN,
		KB_LAYOUT_RUSSIAN, KB_LAYOUT_FRENCH, KB_LAYOUT_GERMAN, KB_LAYOUT_SPANISH,
	};
	for (size_t i = 0; i < sizeof(QUICK_LANGS) / sizeof(QUICK_LANGS[0]) && count < 12; i++) {
		kblayout_t layout = QUICK_LANGS[i];
		if (seen[layout]) continue;
		seen[layout] = true;
		layout_choices[count - 2].kb = kb;
		layout_choices[count - 2].layout = layout;
		items[count].label = kblayout_name(layout);
		items[count].action = kb_layout_pick;
		items[count].user = (void *)(intptr_t)(count - 2);
		items[count].checked = (layout == kb->layout);
		items[count].verbatim = true;
		count++;
	}
	popover_show(lv_event_get_current_target(e), items, count);
}

static void kb_layouts_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb) {
		return;
	}

	popover_item_t items[KB_LAYOUT_COUNT];
	int count = 0;
	for (int i = 0; i < kblayout_in_use_count() && count < KB_LAYOUT_COUNT; i++) {
		kblayout_t layout = kblayout_in_use_at(i);
		layout_choices[count].kb = kb;
		layout_choices[count].layout = layout;
		items[count].label = kblayout_name(layout);
		items[count].action = kb_layout_pick;
		items[count].user = (void *)(intptr_t)count;
		items[count].checked = layout == kb->layout;
		count++;
	}

	// One alphabet in use is not a choice; the press does nothing rather than
	// opening a menu with a single entry that changes nothing -- and the click
	// that follows is then the plain switch to the symbol page, as always.
	if (count > 1) {
		kb->mode_long_pressed = true;
		popover_show(lv_event_get_current_target(e), items, count);
	}
}

// Repaints the letter caps and the shift key for the current mode.
static void kb_refresh_caps(keyboard_t *kb) {
	for (int i = 0; i < kb->key_count; i++) {
		lv_label_set_text(kb->letter_label[i], kb_key_text(kb, kb->key_row[i], kb->key_col[i]));
	}
	lv_label_set_text(kb->mode_label, kb->symbols ? "abc" : "123");

	// Shift wears the caps-lock icon while caps lock is on (set by a fast
	// double tap), on both keyboards.
	lv_image_set_src(kb->shift_icon, kb->caps ? &icon_caps_lock : &icon_shift);
	if (kb->symbols ? kb->symbols2 : kb->shift) {
		lv_obj_set_style_bg_color(kb->shift_btn, theme()->accent, 0);
		lv_obj_set_style_bg_opa(kb->shift_btn, LV_OPA_COVER, 0);
		lv_obj_set_style_image_recolor(kb->shift_icon, theme_on_accent(), 0);
	} else {
		lv_obj_remove_local_style_prop(kb->shift_btn, LV_STYLE_BG_COLOR, 0);
		lv_obj_remove_local_style_prop(kb->shift_btn, LV_STYLE_BG_OPA, 0);
		lv_obj_set_style_image_recolor(kb->shift_icon, theme()->text_primary, 0);
	}
	lv_obj_set_style_image_recolor_opa(kb->shift_icon, LV_OPA_COVER, 0);

	// The T9 caps, from the current mode's table: in letter mode the case
	// follows shift, in number mode the digit sits above its share of symbols.
	for (int i = 0; i < KB_T9_KEYS; i++) {
		if (!kb->t9_label[i]) {
			continue;
		}
		char cap[16];
		if (kb->t9_numbers) {
			const char *cycle = (kb->symbols2 ? KB_T9_NUM2 : KB_T9_NUM)[i];
			if (cycle[1] == '\0') {
				snprintf(cap, sizeof(cap), "%c", cycle[0]);
			} else if (kb->row_h >= KB_T9_CAPS_TWO_LINE_MIN_H) {
				snprintf(cap, sizeof(cap), "%c\n%s", cycle[0], cycle + 1);
			} else {
				// One line on the short rows: the digit first, then its share
				// of symbols, the same order the taps type them in.
				snprintf(cap, sizeof(cap), "%c %s", cycle[0], cycle + 1);
			}
		} else {
			cap[0] = '\0';
			int steps = kb_t9_len(kb, i);
			for (int c = 0; c < steps; c++) {
				size_t at = strlen(cap);
				snprintf(cap + at, sizeof(cap) - at, "%s", kb_t9_step(kb, i, c));
			}
		}
		lv_label_set_text(kb->t9_label[i], cap);
	}
	if (kb->t9_mode_label) {
		lv_label_set_text(kb->t9_mode_label, kb->t9_numbers ? "abc" : "123");
	}
	if (kb->t9_shift_btn && kb->t9_shift_icon) {
		lv_image_set_src(kb->t9_shift_icon, kb->caps ? &icon_caps_lock : &icon_shift);
		// In number mode shift turns to the second symbol set; the 0 is on 9.
		if (kb->t9_numbers ? kb->symbols2 : kb->shift) {
			lv_obj_set_style_bg_color(kb->t9_shift_btn, theme()->accent, 0);
			lv_obj_set_style_bg_opa(kb->t9_shift_btn, LV_OPA_COVER, 0);
			lv_obj_set_style_image_recolor(kb->t9_shift_icon, theme_on_accent(), 0);
		} else {
			lv_obj_remove_local_style_prop(kb->t9_shift_btn, LV_STYLE_BG_COLOR, 0);
			lv_obj_remove_local_style_prop(kb->t9_shift_btn, LV_STYLE_BG_OPA, 0);
			lv_obj_set_style_image_recolor(kb->t9_shift_icon, theme()->text_primary, 0);
		}
		lv_obj_set_style_image_recolor_opa(kb->t9_shift_icon, LV_OPA_COVER, 0);
	}
}

// ---------------------------------------------------------------------------
// T9 multitap
// ---------------------------------------------------------------------------

static void kb_shift_press(keyboard_t *kb); // defined with the shift key, below

// Commits the pending character: the multitap state resets and shift (one-shot
// as on QWERTY, unless caps lock is on) is consumed. The character is already
// in the field; committing only means it stops being replaced.
static void kb_t9_commit(keyboard_t *kb) {
	// Starting a fresh cycle also comes through here. Do not consume an armed
	// one-shot shift unless there really is a character being committed: doing
	// so makes the caps turn upper-case, then types the first tap in lower-case.
	bool had_pending = kb->t9_last_key >= 0;
	kb->t9_last_key = -1;
	kb->t9_tap = 0;
	if (kb->t9_timer) {
		lv_timer_pause(kb->t9_timer);
	}
	if (had_pending && kb->shift && !kb->caps) {
		kb->shift = false;
		kb_refresh_caps(kb);
	}
}

static void kb_t9_timer_cb(lv_timer_t *t) {
	keyboard_t *kb = lv_timer_get_user_data(t);
	if (kb) {
		kb_t9_commit(kb);
	}
}

static void kb_t9_key_cb(lv_event_t *e) {
	key_ref_t *ref = lv_event_get_user_data(e);
	if (!ref || !ref->kb || !ref->kb->field) {
		return;
	}
	keyboard_t *kb = ref->kb;
	int k = ref->index;
	if (k < 0 || k >= KB_T9_KEYS) {
		return;
	}

	// The current mode's cycle: letters from the alphabet in use, or digits
	// with symbols at the tail.
	int len = kb_t9_len(kb, k);
	if (len == 0) {
		return;
	}

	if (kb->t9_last_key == k) {
		// Same key within the pause: advance the cycle, replacing the last
		// character written.
		kb->t9_tap = (kb->t9_tap + 1) % len;
		lv_textarea_delete_char(kb->field);
	} else {
		// Different key: the previous character commits, this one begins.
		kb_t9_commit(kb);
		kb->t9_last_key = k;
		kb->t9_tap = 0;
	}

	lv_textarea_add_text(kb->field, kb_t9_step(kb, k, kb->t9_tap));

	if (kb->t9_timer) {
		lv_timer_reset(kb->t9_timer);
		lv_timer_resume(kb->t9_timer);
	}
}

// The T9 space key: commits the pending character and writes the space. It
// exists in both modes.
static void kb_t9_space_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb || !kb->field) {
		return;
	}
	kb_t9_commit(kb);
	kb->telex_raw = false;
	lv_textarea_add_text(kb->field, " ");
}

// The letters <-> numbers switch: the key that always sits first on the bottom
// row.
static void kb_t9_mode_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb) {
		return;
	}
	if (kb->mode_long_pressed) {
		kb->mode_long_pressed = false;
		return; // the click that ends the press that opened the layout menu
	}
	kb_t9_commit(kb);
	kb->t9_last_key = -1; // a cycle does not carry across a table change
	kb->t9_numbers = !kb->t9_numbers;
	kb->symbols2 = false;
	kb_refresh_caps(kb);
}

// The T9 shift key: shift/caps in letter mode, the second symbol set in number
// mode, where case means nothing.
static void kb_t9_shift_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb) {
		return;
	}
	if (kb->t9_numbers) {
		kb_t9_commit(kb);
		kb->t9_last_key = -1; // a cycle does not carry across a table change
		kb->symbols2 = !kb->symbols2;
		kb_refresh_caps(kb);
		return;
	}
	kb_shift_press(kb);
}

// ---------------------------------------------------------------------------
// Vietnamese Telex IME (Unicode NFC)
//
// Active only on KB_LAYOUT_VIETNAMESE in letter mode and never on password
// fields. Transforms the current word before the cursor in place using
// standard Telex rules (aa/aw/ee/oo/ow/uw/w/dd, tones s/f/r/x/j, tone removal
// z, and double-key undo into raw mode for the remainder of the word).
// ---------------------------------------------------------------------------

#define TELEX_MAX_WORD 16

enum {
	VN_V_A = 0,
	VN_V_AW,
	VN_V_AA,
	VN_V_E,
	VN_V_EE,
	VN_V_I,
	VN_V_O,
	VN_V_OO,
	VN_V_OW,
	VN_V_U,
	VN_V_UW,
	VN_V_Y,
	VN_V_COUNT,
};

// Precomposed Unicode NFC code points indexed by [vowel_id][tone], where
// tone is 0=none, 1=sac, 2=huyen, 3=hoi, 4=nga, 5=nang.
static const uint16_t VN_LOWER[VN_V_COUNT][6] = {
	[VN_V_A]  = {0x0061, 0x00E1, 0x00E0, 0x1EA3, 0x00E3, 0x1EA1},
	[VN_V_AW] = {0x0103, 0x1EAF, 0x1EB1, 0x1EB3, 0x1EB5, 0x1EB7},
	[VN_V_AA] = {0x00E2, 0x1EA5, 0x1EA7, 0x1EA9, 0x1EAB, 0x1EAD},
	[VN_V_E]  = {0x0065, 0x00E9, 0x00E8, 0x1EBB, 0x1EBD, 0x1EB9},
	[VN_V_EE] = {0x00EA, 0x1EBF, 0x1EC1, 0x1EC3, 0x1EC5, 0x1EC7},
	[VN_V_I]  = {0x0069, 0x00ED, 0x00EC, 0x1EC9, 0x0129, 0x1ECB},
	[VN_V_O]  = {0x006F, 0x00F3, 0x00F2, 0x1ECF, 0x00F5, 0x1ECD},
	[VN_V_OO] = {0x00F4, 0x1ED1, 0x1ED3, 0x1ED5, 0x1ED7, 0x1ED9},
	[VN_V_OW] = {0x01A1, 0x1EDB, 0x1EDD, 0x1EDF, 0x1EE1, 0x1EE3},
	[VN_V_U]  = {0x0075, 0x00FA, 0x00F9, 0x1EE7, 0x0169, 0x1EE5},
	[VN_V_UW] = {0x01B0, 0x1EE9, 0x1EEB, 0x1EED, 0x1EEF, 0x1EF1},
	[VN_V_Y]  = {0x0079, 0x00FD, 0x1EF3, 0x1EF7, 0x1EF9, 0x1EF5},
};

static const uint16_t VN_UPPER[VN_V_COUNT][6] = {
	[VN_V_A]  = {0x0041, 0x00C1, 0x00C0, 0x1EA2, 0x00C3, 0x1EA0},
	[VN_V_AW] = {0x0102, 0x1EAE, 0x1EB0, 0x1EB2, 0x1EB4, 0x1EB6},
	[VN_V_AA] = {0x00C2, 0x1EA4, 0x1EA6, 0x1EA8, 0x1EAA, 0x1EAC},
	[VN_V_E]  = {0x0045, 0x00C9, 0x00C8, 0x1EBA, 0x1EBC, 0x1EB8},
	[VN_V_EE] = {0x00CA, 0x1EBE, 0x1EC0, 0x1EC2, 0x1EC4, 0x1EC6},
	[VN_V_I]  = {0x0049, 0x00CD, 0x00CC, 0x1EC8, 0x0128, 0x1ECA},
	[VN_V_O]  = {0x004F, 0x00D3, 0x00D2, 0x1ECE, 0x00D5, 0x1ECC},
	[VN_V_OO] = {0x00D4, 0x1ED0, 0x1ED2, 0x1ED4, 0x1ED6, 0x1ED8},
	[VN_V_OW] = {0x01A0, 0x1EDA, 0x1EDC, 0x1EDE, 0x1EE0, 0x1EE2},
	[VN_V_U]  = {0x0055, 0x00DA, 0x00D9, 0x1EE6, 0x0168, 0x1EE4},
	[VN_V_UW] = {0x01AF, 0x1EE8, 0x1EEA, 0x1EEC, 0x1EEE, 0x1EF0},
	[VN_V_Y]  = {0x0059, 0x00DD, 0x1EF2, 0x1EF6, 0x1EF8, 0x1EF4},
};

static bool vn_decode_vowel(uint32_t cp, int *vid_out, int *tone_out, bool *upper_out) {
	if (cp > 0xFFFF) {
		return false;
	}
	uint16_t u = (uint16_t)cp;
	for (int v = 0; v < VN_V_COUNT; v++) {
		for (int t = 0; t < 6; t++) {
			if (VN_LOWER[v][t] == u) {
				if (vid_out) {
					*vid_out = v;
				}
				if (tone_out) {
					*tone_out = t;
				}
				if (upper_out) {
					*upper_out = false;
				}
				return true;
			}
			if (VN_UPPER[v][t] == u) {
				if (vid_out) {
					*vid_out = v;
				}
				if (tone_out) {
					*tone_out = t;
				}
				if (upper_out) {
					*upper_out = true;
				}
				return true;
			}
		}
	}
	return false;
}

static uint32_t vn_encode_vowel(int vid, int tone, bool upper) {
	return upper ? VN_UPPER[vid][tone] : VN_LOWER[vid][tone];
}

static char vn_vowel_base(int vid) {
	switch (vid) {
	case VN_V_A:
	case VN_V_AW:
	case VN_V_AA:
		return 'a';
	case VN_V_E:
	case VN_V_EE:
		return 'e';
	case VN_V_I:
		return 'i';
	case VN_V_O:
	case VN_V_OO:
	case VN_V_OW:
		return 'o';
	case VN_V_U:
	case VN_V_UW:
		return 'u';
	case VN_V_Y:
		return 'y';
	default:
		return 0;
	}
}

static bool vn_vowel_is_modified(int vid) {
	return vid == VN_V_AW || vid == VN_V_AA || vid == VN_V_EE || vid == VN_V_OO || vid == VN_V_OW || vid == VN_V_UW;
}

static bool vn_is_letter(uint32_t cp) {
	if ((cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z')) {
		return true;
	}
	if (cp == 0x0110 || cp == 0x0111) {
		return true;
	}
	return vn_decode_vowel(cp, NULL, NULL, NULL);
}

static char vn_ascii_lower(uint32_t cp) {
	if (cp >= 'A' && cp <= 'Z') {
		return (char)(cp + ('a' - 'A'));
	}
	if (cp >= 'a' && cp <= 'z') {
		return (char)cp;
	}
	return 0;
}

static int vn_utf8_decode_one(const char *s, uint32_t *cp_out) {
	unsigned char c = (unsigned char)s[0];
	if (c < 0x80) {
		*cp_out = c;
		return 1;
	}
	if ((c & 0xE0) == 0xC0 && s[1]) {
		*cp_out = ((uint32_t)(c & 0x1F) << 6) | (uint32_t)((unsigned char)s[1] & 0x3F);
		return 2;
	}
	if ((c & 0xF0) == 0xE0 && s[1] && s[2]) {
		*cp_out = ((uint32_t)(c & 0x0F) << 12) | ((uint32_t)((unsigned char)s[1] & 0x3F) << 6) |
				  (uint32_t)((unsigned char)s[2] & 0x3F);
		return 3;
	}
	if ((c & 0xF8) == 0xF0 && s[1] && s[2] && s[3]) {
		*cp_out = ((uint32_t)(c & 0x07) << 18) | ((uint32_t)((unsigned char)s[1] & 0x3F) << 12) |
				  ((uint32_t)((unsigned char)s[2] & 0x3F) << 6) | (uint32_t)((unsigned char)s[3] & 0x3F);
		return 4;
	}
	*cp_out = c;
	return 1;
}

static int vn_utf8_encode_one(uint32_t cp, char *out) {
	if (cp < 0x80) {
		out[0] = (char)cp;
		return 1;
	}
	if (cp < 0x800) {
		out[0] = (char)(0xC0 | (cp >> 6));
		out[1] = (char)(0x80 | (cp & 0x3F));
		return 2;
	}
	if (cp < 0x10000) {
		out[0] = (char)(0xE0 | (cp >> 12));
		out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
		out[2] = (char)(0x80 | (cp & 0x3F));
		return 3;
	}
	out[0] = (char)(0xF0 | (cp >> 18));
	out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
	out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
	out[3] = (char)(0x80 | (cp & 0x3F));
	return 4;
}

static int vn_count_vowel_clusters(const uint32_t *w, int len) {
	int clusters = 0;
	bool in_vowel = false;
	for (int i = 0; i < len; i++) {
		bool is_v = vn_decode_vowel(w[i], NULL, NULL, NULL);
		if (is_v && !in_vowel) {
			clusters++;
		}
		in_vowel = is_v;
	}
	return clusters;
}

static int vn_collect_nucleus(const uint32_t *w, int len, int *idx_out, int max_out) {
	int raw[TELEX_MAX_WORD];
	int raw_n = 0;
	for (int i = 0; i < len && raw_n < TELEX_MAX_WORD; i++) {
		if (vn_decode_vowel(w[i], NULL, NULL, NULL)) {
			raw[raw_n++] = i;
		}
	}
	int start = 0;
	if (raw_n >= 2 && raw[0] == 1) {
		char c0 = vn_ascii_lower(w[0]);
		int v0 = 0;
		if (vn_decode_vowel(w[1], &v0, NULL, NULL)) {
			char b0 = vn_vowel_base(v0);
			if ((c0 == 'q' && b0 == 'u') || (c0 == 'g' && b0 == 'i')) {
				start = 1;
			}
		}
	}
	int n = 0;
	for (int i = start; i < raw_n && n < max_out; i++) {
		idx_out[n++] = raw[i];
	}
	return n;
}

static int vn_tone_target(const uint32_t *w, int len) {
	int nuc[TELEX_MAX_WORD];
	int n = vn_collect_nucleus(w, len, nuc, TELEX_MAX_WORD);
	if (n <= 0) {
		return -1;
	}
	if (n == 1) {
		return nuc[0];
	}
	int mod_idx = -1;
	for (int i = 0; i < n; i++) {
		int vid = 0;
		if (vn_decode_vowel(w[nuc[i]], &vid, NULL, NULL) && vn_vowel_is_modified(vid)) {
			mod_idx = nuc[i];
		}
	}
	if (mod_idx >= 0) {
		return mod_idx;
	}
	if (n >= 3) {
		return nuc[1];
	}
	bool has_coda = (nuc[n - 1] < len - 1);
	if (has_coda) {
		return nuc[1];
	}
	int v0 = 0, v1 = 0;
	vn_decode_vowel(w[nuc[0]], &v0, NULL, NULL);
	vn_decode_vowel(w[nuc[1]], &v1, NULL, NULL);
	char b0 = vn_vowel_base(v0);
	char b1 = vn_vowel_base(v1);
	if ((b0 == 'o' && (b1 == 'a' || b1 == 'e')) || (b0 == 'u' && b1 == 'y')) {
		return nuc[1];
	}
	return nuc[0];
}

static int vn_get_and_clear_tone(uint32_t *w, int len) {
	int found = 0;
	for (int i = 0; i < len; i++) {
		int vid = 0, tone = 0;
		bool upper = false;
		if (vn_decode_vowel(w[i], &vid, &tone, &upper) && tone != 0) {
			if (found == 0) {
				found = tone;
			}
			w[i] = vn_encode_vowel(vid, 0, upper);
		}
	}
	return found;
}

static void vn_apply_tone(uint32_t *w, int len, int tone) {
	if (tone <= 0 || tone > 5) {
		return;
	}
	int target = vn_tone_target(w, len);
	if (target < 0) {
		return;
	}
	int vid = 0, old_tone = 0;
	bool upper = false;
	if (vn_decode_vowel(w[target], &vid, &old_tone, &upper)) {
		w[target] = vn_encode_vowel(vid, tone, upper);
	}
}

static void vn_reposition_tone(uint32_t *w, int len) {
	int tone = vn_get_and_clear_tone(w, len);
	if (tone != 0) {
		vn_apply_tone(w, len, tone);
	}
}

static bool kb_telex_try_apply(keyboard_t *kb, char ch) {
	const char *text = lv_textarea_get_text(kb->field);
	if (!text) {
		text = "";
	}
	uint32_t cursor = lv_textarea_get_cursor_pos(kb->field);

	uint32_t old_w[TELEX_MAX_WORD];
	int wlen = 0;
	bool overflow = false;
	uint32_t idx = 0;
	for (const char *p = text; *p && idx < cursor;) {
		uint32_t cp = 0;
		p += vn_utf8_decode_one(p, &cp);
		idx++;
		if (vn_is_letter(cp)) {
			if (wlen < TELEX_MAX_WORD) {
				old_w[wlen++] = cp;
			} else {
				overflow = true;
			}
		} else {
			wlen = 0;
			overflow = false;
		}
	}

	if (wlen == 0) {
		kb->telex_raw = false;
	}
	if (kb->telex_raw || overflow || wlen > 8) {
		return false;
	}
	if (vn_count_vowel_clusters(old_w, wlen) > 1) {
		return false;
	}

	uint32_t new_w[TELEX_MAX_WORD];
	memcpy(new_w, old_w, (size_t)wlen * sizeof(uint32_t));
	int nlen = wlen;
	bool changed = false;
	char k = vn_ascii_lower((uint32_t)(unsigned char)ch);

	if (k == 'd' && wlen >= 1) {
		if (new_w[0] == 'd' || new_w[0] == 'D') {
			new_w[0] = (new_w[0] == 'D') ? 0x0110 : 0x0111;
			changed = true;
		} else if (new_w[0] == 0x0110 || new_w[0] == 0x0111) {
			new_w[0] = (new_w[0] == 0x0110) ? 'D' : 'd';
			if (nlen < TELEX_MAX_WORD) {
				new_w[nlen++] = (uint32_t)(unsigned char)ch;
			}
			kb->telex_raw = true;
			changed = true;
		}
	} else if (k == 'a' || k == 'e' || k == 'o') {
		int target_vid = (k == 'a') ? VN_V_AA : (k == 'e' ? VN_V_EE : VN_V_OO);
		int plain_vid = (k == 'a') ? VN_V_A : (k == 'e' ? VN_V_E : VN_V_O);
		for (int i = wlen - 1; i >= 0; i--) {
			int vid = 0, tone = 0;
			bool upper = false;
			if (!vn_decode_vowel(new_w[i], &vid, &tone, &upper) || vn_vowel_base(vid) != k) {
				continue;
			}
			if (vid == target_vid) {
				new_w[i] = vn_encode_vowel(plain_vid, tone, upper);
				if (nlen < TELEX_MAX_WORD) {
					new_w[nlen++] = (uint32_t)(unsigned char)ch;
				}
				vn_reposition_tone(new_w, nlen);
				kb->telex_raw = true;
			} else {
				new_w[i] = vn_encode_vowel(target_vid, tone, upper);
				vn_reposition_tone(new_w, nlen);
			}
			changed = true;
			break;
		}
	} else if (k == 'w') {
		for (int i = 0; i + 1 < wlen; i++) {
			if (i == 1 && vn_ascii_lower(new_w[0]) == 'q') {
				continue;
			}
			int v0 = 0, t0 = 0, v1 = 0, t1 = 0;
			bool u0 = false, u1 = false;
			if (!vn_decode_vowel(new_w[i], &v0, &t0, &u0) || !vn_decode_vowel(new_w[i + 1], &v1, &t1, &u1)) {
				continue;
			}
			if ((v0 == VN_V_U || v0 == VN_V_UW) && (v1 == VN_V_O || v1 == VN_V_OW)) {
				if (v0 == VN_V_UW && v1 == VN_V_OW) {
					new_w[i] = vn_encode_vowel(VN_V_U, t0, u0);
					new_w[i + 1] = vn_encode_vowel(VN_V_O, t1, u1);
					if (nlen < TELEX_MAX_WORD) {
						new_w[nlen++] = (uint32_t)(unsigned char)ch;
					}
					vn_reposition_tone(new_w, nlen);
					kb->telex_raw = true;
				} else {
					new_w[i] = vn_encode_vowel(VN_V_UW, t0, u0);
					new_w[i + 1] = vn_encode_vowel(VN_V_OW, t1, u1);
					vn_reposition_tone(new_w, nlen);
				}
				changed = true;
				break;
			}
		}

		if (!changed) {
			int nuc[TELEX_MAX_WORD];
			int nuc_n = vn_collect_nucleus(new_w, wlen, nuc, TELEX_MAX_WORD);
			for (int j = nuc_n - 1; j >= 0; j--) {
				int i = nuc[j];
				int vid = 0, tone = 0;
				bool upper = false;
				if (!vn_decode_vowel(new_w[i], &vid, &tone, &upper)) {
					continue;
				}
				char b = vn_vowel_base(vid);
				if (b != 'a' && b != 'o' && b != 'u') {
					continue;
				}
				int target_vid = (b == 'a') ? VN_V_AW : (b == 'o' ? VN_V_OW : VN_V_UW);
				int plain_vid = (b == 'a') ? VN_V_A : (b == 'o' ? VN_V_O : VN_V_U);
				if (vid == target_vid) {
					if (b == 'u' && wlen == 1 && tone == 0) {
						new_w[0] = (uint32_t)(unsigned char)ch;
					} else {
						new_w[i] = vn_encode_vowel(plain_vid, tone, upper);
						if (nlen < TELEX_MAX_WORD) {
							new_w[nlen++] = (uint32_t)(unsigned char)ch;
						}
						vn_reposition_tone(new_w, nlen);
					}
					kb->telex_raw = true;
				} else {
					new_w[i] = vn_encode_vowel(target_vid, tone, upper);
					vn_reposition_tone(new_w, nlen);
				}
				changed = true;
				break;
			}
		}

		if (!changed && vn_count_vowel_clusters(new_w, wlen) == 0 && nlen < TELEX_MAX_WORD) {
			new_w[nlen++] = vn_encode_vowel(VN_V_UW, 0, ch == 'W');
			changed = true;
		}
	} else if (k == 's' || k == 'f' || k == 'r' || k == 'x' || k == 'j' || k == 'z') {
		int nuc[TELEX_MAX_WORD];
		int nuc_n = vn_collect_nucleus(new_w, wlen, nuc, TELEX_MAX_WORD);
		if (nuc_n > 0) {
			int want = 0;
			if (k == 's') {
				want = 1;
			} else if (k == 'f') {
				want = 2;
			} else if (k == 'r') {
				want = 3;
			} else if (k == 'x') {
				want = 4;
			} else if (k == 'j') {
				want = 5;
			}
			int cur = vn_get_and_clear_tone(new_w, nlen);
			if (k == 'z') {
				if (cur != 0) {
					changed = true;
				}
			} else if (cur == want) {
				if (nlen < TELEX_MAX_WORD) {
					new_w[nlen++] = (uint32_t)(unsigned char)ch;
				}
				kb->telex_raw = true;
				changed = true;
			} else {
				vn_apply_tone(new_w, nlen, want);
				changed = true;
			}
		}
	}

	if (!changed && wlen > 0 && nlen < TELEX_MAX_WORD) {
		int cur = vn_get_and_clear_tone(new_w, nlen);
		if (cur != 0) {
			new_w[nlen++] = (uint32_t)(unsigned char)ch;
			if (vn_count_vowel_clusters(new_w, nlen) <= 1 && nlen <= 8) {
				vn_apply_tone(new_w, nlen, cur);
				for (int i = 0; i < wlen; i++) {
					if (new_w[i] != old_w[i]) {
						changed = true;
						break;
					}
				}
			}
		}
	}

	if (!changed) {
		return false;
	}

	int prefix = 0;
	while (prefix < wlen && prefix < nlen && old_w[prefix] == new_w[prefix]) {
		prefix++;
	}
	for (int i = 0; i < wlen - prefix; i++) {
		lv_textarea_delete_char(kb->field);
	}
	char out[TELEX_MAX_WORD * 4 + 1];
	int out_len = 0;
	for (int i = prefix; i < nlen && out_len + 4 < (int)sizeof(out); i++) {
		out_len += vn_utf8_encode_one(new_w[i], out + out_len);
	}
	out[out_len] = '\0';
	if (out_len > 0) {
		lv_textarea_add_text(kb->field, out);
	}
	return true;
}

// ---------------------------------------------------------------------------
// keys
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// Korean 2-Beolsik Hangul composer & Japanese Romaji -> Kana converter
// ---------------------------------------------------------------------------

static uint32_t kb_utf8_decode_last(const char *s, size_t *bytes_out) {
	if (bytes_out) *bytes_out = 0;
	if (!s || !s[0]) return 0;
	size_t len = strlen(s);
	size_t pos = len;
	while (pos > 0 && ((unsigned char)s[pos - 1] & 0xC0) == 0x80) pos--;
	if (pos == 0) return 0;
	const unsigned char *p = (const unsigned char *)(s + pos - 1);
	size_t n = len - (pos - 1);
	uint32_t cp = 0;
	if (n >= 1 && p[0] < 0x80) { cp = p[0]; n = 1; }
	else if (n >= 2 && (p[0] & 0xE0) == 0xC0) { cp = ((uint32_t)(p[0] & 0x1F) << 6) | (p[1] & 0x3F); n = 2; }
	else if (n >= 3 && (p[0] & 0xF0) == 0xE0) { cp = ((uint32_t)(p[0] & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F); n = 3; }
	else if (n >= 4 && (p[0] & 0xF8) == 0xF0) { cp = ((uint32_t)(p[0] & 0x07) << 18) | ((uint32_t)(p[1] & 0x3F) << 12) | ((uint32_t)(p[2] & 0x3F) << 6) | (p[3] & 0x3F); n = 4; }
	else return 0;
	if (bytes_out) *bytes_out = n;
	return cp;
}

static const uint16_t KO_CHO[19] = {
	0x3131,0x3132,0x3134,0x3137,0x3138,0x3139,0x3141,0x3142,0x3143,0x3145,
	0x3146,0x3147,0x3148,0x3149,0x314A,0x314B,0x314C,0x314D,0x314E
};
static const uint16_t KO_JONG[28] = {
	0,0x3131,0x3132,0x3133,0x3134,0x3135,0x3136,0x3137,0x3139,0x313A,
	0x313B,0x313C,0x313D,0x313E,0x313F,0x3140,0x3141,0x3142,0x3144,0x3145,
	0x3146,0x3147,0x3148,0x314A,0x314B,0x314C,0x314D,0x314E
};

static int ko_cho_idx(uint32_t cp) {
	for (int i = 0; i < 19; i++) if (KO_CHO[i] == cp) return i;
	return -1;
}
static int ko_jung_idx(uint32_t cp) {
	return (cp >= 0x314F && cp <= 0x3163) ? (int)(cp - 0x314F) : -1;
}
static int ko_jong_idx(uint32_t cp) {
	for (int i = 1; i < 28; i++) if (KO_JONG[i] == cp) return i;
	return -1;
}
static int ko_combine_vowel(int a, int b) {
	if (a == 8 && b == 0) return 9;   /* ㅗ+ㅏ=ㅘ */
	if (a == 8 && b == 1) return 10;  /* ㅗ+ㅐ=ㅙ */
	if (a == 8 && b == 20) return 11; /* ㅗ+ㅣ=ㅚ */
	if (a == 13 && b == 4) return 14; /* ㅜ+ㅓ=ㅝ */
	if (a == 13 && b == 5) return 15; /* ㅜ+ㅔ=ㅞ */
	if (a == 13 && b == 20) return 16;/* ㅜ+ㅣ=ㅟ */
	if (a == 18 && b == 20) return 19;/* ㅡ+ㅣ=ㅢ */
	return -1;
}
static int ko_split_vowel(int v, int *first) {
	switch (v) {
		case 9: *first = 8; return 0;
		case 10: *first = 8; return 1;
		case 11: *first = 8; return 20;
		case 14: *first = 13; return 4;
		case 15: *first = 13; return 5;
		case 16: *first = 13; return 20;
		case 19: *first = 18; return 20;
		default: return -1;
	}
}
static int ko_combine_jong(int a, int b) {
	if (a == 1 && b == 19) return 3;   /* ㄳ */
	if (a == 4 && b == 22) return 5;   /* ㄵ */
	if (a == 4 && b == 27) return 6;   /* ㄶ */
	if (a == 8 && b == 1) return 9;    /* ㄺ */
	if (a == 8 && b == 16) return 10;  /* ㄻ */
	if (a == 8 && b == 17) return 11;  /* ㄼ */
	if (a == 8 && b == 19) return 12;  /* ㄽ */
	if (a == 8 && b == 25) return 13;  /* ㄾ */
	if (a == 8 && b == 26) return 14;  /* ㄿ */
	if (a == 8 && b == 27) return 15;  /* ㅀ */
	if (a == 17 && b == 19) return 18; /* ㅄ */
	return -1;
}
static bool ko_split_jong(int j, int *first, int *second) {
	switch (j) {
		case 3: *first = 1; *second = 19; return true;
		case 5: *first = 4; *second = 22; return true;
		case 6: *first = 4; *second = 27; return true;
		case 9: *first = 8; *second = 1; return true;
		case 10: *first = 8; *second = 16; return true;
		case 11: *first = 8; *second = 17; return true;
		case 12: *first = 8; *second = 19; return true;
		case 13: *first = 8; *second = 25; return true;
		case 14: *first = 8; *second = 26; return true;
		case 15: *first = 8; *second = 27; return true;
		case 18: *first = 17; *second = 19; return true;
		default: return false;
	}
}
static void kb_add_cp(lv_obj_t *field, uint32_t cp) {
	char buf[5];
	int n = vn_utf8_encode_one(cp, buf);
	buf[n] = '\0';
	if (n > 0) lv_textarea_add_text(field, buf);
}
static uint32_t ko_compose(int cho, int jung, int jong) {
	return 0xAC00u + (uint32_t)((cho * 21 + jung) * 28 + jong);
}

static bool kb_korean_type(keyboard_t *kb, const char *text) {
	size_t nb = 0;
	uint32_t in_cp = kb_utf8_decode_last(text, &nb);
	int in_cho = ko_cho_idx(in_cp);
	int in_jung = ko_jung_idx(in_cp);
	int in_jong = ko_jong_idx(in_cp);
	if (in_cho < 0 && in_jung < 0) return false;

	const char *cur = lv_textarea_get_text(kb->field);
	uint32_t prev = kb_utf8_decode_last(cur, NULL);
	if (prev == 0) return false;

	/* Jamo + Vowel -> Syllable */
	int p_cho = ko_cho_idx(prev);
	if (p_cho >= 0 && in_jung >= 0) {
		lv_textarea_delete_char(kb->field);
		kb_add_cp(kb->field, ko_compose(p_cho, in_jung, 0));
		return true;
	}
	/* Standalone vowel + vowel -> compound vowel */
	int p_jung = ko_jung_idx(prev);
	if (p_jung >= 0 && in_jung >= 0) {
		int cv = ko_combine_vowel(p_jung, in_jung);
		if (cv >= 0) {
			lv_textarea_delete_char(kb->field);
			kb_add_cp(kb->field, 0x314Fu + (uint32_t)cv);
			return true;
		}
		return false;
	}
	/* Composed Hangul syllable */
	if (prev >= 0xAC00u && prev <= 0xD7A3u) {
		int idx = (int)(prev - 0xAC00u);
		int jong = idx % 28;
		int jung = (idx / 28) % 21;
		int cho = idx / (28 * 21);
		if (jong == 0) {
			if (in_jung >= 0) {
				int cv = ko_combine_vowel(jung, in_jung);
				if (cv >= 0) {
					lv_textarea_delete_char(kb->field);
					kb_add_cp(kb->field, ko_compose(cho, cv, 0));
					return true;
				}
			} else if (in_jong > 0) {
				lv_textarea_delete_char(kb->field);
				kb_add_cp(kb->field, ko_compose(cho, jung, in_jong));
				return true;
			}
		} else {
			if (in_jung >= 0) {
				int j1 = 0, j2 = 0;
				lv_textarea_delete_char(kb->field);
				if (ko_split_jong(jong, &j1, &j2)) {
					int ncho = ko_cho_idx(KO_JONG[j2]);
					kb_add_cp(kb->field, ko_compose(cho, jung, j1));
					kb_add_cp(kb->field, ko_compose(ncho >= 0 ? ncho : 11, in_jung, 0));
				} else {
					int ncho = ko_cho_idx(KO_JONG[jong]);
					kb_add_cp(kb->field, ko_compose(cho, jung, 0));
					kb_add_cp(kb->field, ko_compose(ncho >= 0 ? ncho : 11, in_jung, 0));
				}
				return true;
			} else if (in_jong > 0) {
				int cj = ko_combine_jong(jong, in_jong);
				if (cj > 0) {
					lv_textarea_delete_char(kb->field);
					kb_add_cp(kb->field, ko_compose(cho, jung, cj));
					return true;
				}
			}
		}
	}
	return false;
}

static bool kb_korean_backspace(keyboard_t *kb) {
	if (kb->layout != KB_LAYOUT_KOREAN || kb->symbols) return false;
	const char *cur = lv_textarea_get_text(kb->field);
	uint32_t prev = kb_utf8_decode_last(cur, NULL);
	if (prev < 0xAC00u || prev > 0xD7A3u) return false;
	int idx = (int)(prev - 0xAC00u);
	int jong = idx % 28;
	int jung = (idx / 28) % 21;
	int cho = idx / (28 * 21);
	lv_textarea_delete_char(kb->field);
	if (jong > 0) {
		int j1 = 0, j2 = 0;
		kb_add_cp(kb->field, ko_compose(cho, jung, ko_split_jong(jong, &j1, &j2) ? j1 : 0));
	} else {
		int v1 = 0;
		if (ko_split_vowel(jung, &v1) >= 0) {
			kb_add_cp(kb->field, ko_compose(cho, v1, 0));
		} else {
			kb_add_cp(kb->field, KO_CHO[cho]);
		}
	}
	return true;
}

static const struct { const char *rom; uint16_t hira[2]; } JA_MAP[] = {
	{"kya",{0x304D,0x3083}},{"kyu",{0x304D,0x3085}},{"kyo",{0x304D,0x3087}},
	{"sha",{0x3057,0x3083}},{"shi",{0x3057,0}},{"shu",{0x3057,0x3085}},{"sho",{0x3057,0x3087}},
	{"cha",{0x3061,0x3083}},{"chi",{0x3061,0}},{"chu",{0x3061,0x3085}},{"cho",{0x3061,0x3087}},
	{"tsu",{0x3064,0}},
	{"nya",{0x306B,0x3083}},{"nyu",{0x306B,0x3085}},{"nyo",{0x306B,0x3087}},
	{"hya",{0x3072,0x3083}},{"hyu",{0x3072,0x3085}},{"hyo",{0x3072,0x3087}},
	{"mya",{0x307F,0x3083}},{"myu",{0x307F,0x3085}},{"myo",{0x307F,0x3087}},
	{"rya",{0x308A,0x3083}},{"ryu",{0x308A,0x3085}},{"ryo",{0x308A,0x3087}},
	{"gya",{0x304E,0x3083}},{"gyu",{0x304E,0x3085}},{"gyo",{0x304E,0x3087}},
	{"ja",{0x3058,0x3083}},{"ji",{0x3058,0}},{"ju",{0x3058,0x3085}},{"jo",{0x3058,0x3087}},
	{"bya",{0x3073,0x3083}},{"byu",{0x3073,0x3085}},{"byo",{0x3073,0x3087}},
	{"pya",{0x3074,0x3083}},{"pyu",{0x3074,0x3085}},{"pyo",{0x3074,0x3087}},
	{"ka",{0x304B,0}},{"ki",{0x304D,0}},{"ku",{0x304F,0}},{"ke",{0x3051,0}},{"ko",{0x3053,0}},
	{"sa",{0x3055,0}},{"si",{0x3057,0}},{"su",{0x3059,0}},{"se",{0x305B,0}},{"so",{0x305D,0}},
	{"ta",{0x305F,0}},{"ti",{0x3061,0}},{"tu",{0x3064,0}},{"te",{0x3066,0}},{"to",{0x3068,0}},
	{"na",{0x306A,0}},{"ni",{0x306B,0}},{"nu",{0x306C,0}},{"ne",{0x306D,0}},{"no",{0x306E,0}},
	{"ha",{0x306F,0}},{"hi",{0x3072,0}},{"fu",{0x3075,0}},{"hu",{0x3075,0}},{"he",{0x3078,0}},{"ho",{0x307B,0}},
	{"ma",{0x307E,0}},{"mi",{0x307F,0}},{"mu",{0x3080,0}},{"me",{0x3081,0}},{"mo",{0x3082,0}},
	{"ya",{0x3084,0}},{"yu",{0x3086,0}},{"yo",{0x3088,0}},
	{"ra",{0x3089,0}},{"ri",{0x308A,0}},{"ru",{0x308B,0}},{"re",{0x308C,0}},{"ro",{0x308D,0}},
	{"wa",{0x308F,0}},{"wo",{0x3092,0}},{"nn",{0x3093,0}},{"n'",{0x3093,0}},
	{"ga",{0x304C,0}},{"gi",{0x304E,0}},{"gu",{0x3050,0}},{"ge",{0x3052,0}},{"go",{0x3054,0}},
	{"za",{0x3056,0}},{"zi",{0x3058,0}},{"zu",{0x305A,0}},{"ze",{0x305C,0}},{"zo",{0x305E,0}},
	{"da",{0x3060,0}},{"di",{0x3062,0}},{"du",{0x3065,0}},{"de",{0x3067,0}},{"do",{0x3069,0}},
	{"ba",{0x3070,0}},{"bi",{0x3073,0}},{"bu",{0x3076,0}},{"be",{0x3079,0}},{"bo",{0x307C,0}},
	{"pa",{0x3071,0}},{"pi",{0x3074,0}},{"pu",{0x3077,0}},{"pe",{0x307A,0}},{"po",{0x307D,0}},
	{"a",{0x3042,0}},{"i",{0x3044,0}},{"u",{0x3046,0}},{"e",{0x3048,0}},{"o",{0x304A,0}},
};

static bool kb_japanese_type(keyboard_t *kb, char ch) {
	if (lv_textarea_get_password_mode(kb->field)) return false;
	bool kata = kb->shift || kb->caps;
	char lc = (ch >= 'A' && ch <= 'Z') ? (char)(ch - 'A' + 'a') : ch;
	if (!((lc >= 'a' && lc <= 'z') || lc == '\'')) return false;

	const char *cur = lv_textarea_get_text(kb->field);
	size_t clen = cur ? strlen(cur) : 0;
	char tail[5];
	int tlen = 0;
	int take = (clen >= 2) ? 2 : (int)clen;
	for (int i = take; i > 0; i--) {
		unsigned char c = (unsigned char)cur[clen - (size_t)i];
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
			tail[tlen++] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : (char)c;
		} else {
			tlen = 0;
		}
	}
	tail[tlen++] = lc;
	tail[tlen] = '\0';

	for (int start = 0; start < tlen; start++) {
		const char *cand = tail + start;
		size_t need = strlen(cand);
		for (size_t i = 0; i < sizeof(JA_MAP) / sizeof(JA_MAP[0]); i++) {
			if (strcmp(cand, JA_MAP[i].rom) == 0) {
				for (size_t d = 0; d + 1 < need; d++) {
					lv_textarea_delete_char(kb->field);
				}
				uint32_t off = kata ? 0x60u : 0u;
				kb_add_cp(kb->field, JA_MAP[i].hira[0] + off);
				if (JA_MAP[i].hira[1]) kb_add_cp(kb->field, JA_MAP[i].hira[1] + off);
				return true;
			}
		}
	}
	/* Double consonant sokuon (e.g., kk -> っk, tt -> っt) */
	if (tlen >= 2 && tail[tlen - 2] == lc && lc != 'n' &&
		lc != 'a' && lc != 'i' && lc != 'u' && lc != 'e' && lc != 'o' && lc != '\'') {
		lv_textarea_delete_char(kb->field);
		kb_add_cp(kb->field, kata ? 0x30C3u : 0x3063u);
		char one[2] = {lc, '\0'};
		lv_textarea_add_text(kb->field, one);
		return true;
	}
	return false;
}

// Writes one letter and consumes a one-shot shift.
static void kb_type(keyboard_t *kb, const char *text) {
	if (kb->symbols) {
		kb->telex_raw = false;
		lv_textarea_add_text(kb->field, text);
		return; // on the symbol pages shift picks the page and stays
	}
	bool handled = false;
	if (kb->layout == KB_LAYOUT_VIETNAMESE && !lv_textarea_get_password_mode(kb->field) && text && text[0] &&
		!text[1] && ((text[0] >= 'a' && text[0] <= 'z') || (text[0] >= 'A' && text[0] <= 'Z'))) {
		handled = kb_telex_try_apply(kb, text[0]);
	} else if (kb->layout == KB_LAYOUT_JAPANESE && text && text[0] && !text[1]) {
		handled = kb_japanese_type(kb, text[0]);
	} else if (kb->layout == KB_LAYOUT_KOREAN && !lv_textarea_get_password_mode(kb->field) && text && text[0]) {
		handled = kb_korean_type(kb, text);
	}
	if (!handled) {
		lv_textarea_add_text(kb->field, text);
	}
	if (kb->shift && !kb->caps && kb->layout != KB_LAYOUT_JAPANESE) {
		kb->shift = false; // one-shot, like every phone keyboard, unless caps lock
		kb_refresh_caps(kb);
	}
}

static void kb_letter_cb(lv_event_t *e) {
	key_ref_t *ref = lv_event_get_user_data(e);
	if (!ref || !ref->kb->field) {
		return;
	}
	keyboard_t *kb = ref->kb;
	int index = ref->index;
	if (index < 0 || index >= kb->key_count) {
		return;
	}

	if (kb->variant_swallow) {
		kb->variant_swallow = false; // the hold wrote its letter on release
		return;
	}
	kb_type(kb, kb_key_text(kb, kb->key_row[index], kb->key_col[index]));
}

// A second shift tap within this window turns caps lock on.
#define KB_CAPS_DOUBLE_TAP_MS 350

// Shift behaves as on iOS: one tap arms a one-shot capital (another disarms
// it); two fast taps turn caps lock on -- the icon changes and upper case
// stays until shift is pressed again, which returns to lower case.
static void kb_shift_press(keyboard_t *kb) {
	uint32_t now = lv_tick_get();
	if (kb->caps) {
		kb->caps = false; // one tap leaves caps lock, back to lower case
		kb->shift = false;
	} else if (kb->shift && now - kb->shift_tap_ms <= KB_CAPS_DOUBLE_TAP_MS) {
		kb->caps = true; // the fast second tap: caps lock
	} else {
		kb->shift = !kb->shift;
	}
	kb->shift_tap_ms = now;
	kb_refresh_caps(kb);
}

static void kb_shift_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb) {
		return;
	}
	if (kb->symbols) {
		kb->symbols2 = !kb->symbols2;
		kb_apply_layout(kb);
		return;
	}
	kb_shift_press(kb);
}

static void kb_delete_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (kb && kb->field) {
		// A pending T9 character is exactly the one being deleted, so the
		// cycle resets without consuming shift.
		kb->t9_last_key = -1;
		kb->t9_tap = 0;
		kb->telex_raw = false;
		if (kb->t9_timer) {
			lv_timer_pause(kb->t9_timer);
		}
		if (!kb_korean_backspace(kb)) {
			lv_textarea_delete_char(kb->field);
		}
	}
}

static void kb_mode_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (!kb) {
		return;
	}
	// A long press on this key opens the layout menu, and LVGL sends the click
	// that ends the same press straight after it. Without this the menu comes up
	// over a keyboard that has just switched to its symbol page.
	if (kb->mode_long_pressed) {
		kb->mode_long_pressed = false;
		return;
	}
	kb->symbols = !kb->symbols;
	kb->symbols2 = false;
	kb->shift = false;
	// Not just a repaint: the symbol page and the alphabet do not have the same
	// number of keys per row, so the keys have to be dealt out again.
	kb_apply_layout(kb);
}

static void kb_space_cb(lv_event_t *e) {
	keyboard_t *kb = lv_event_get_user_data(e);
	if (kb && kb->field) {
		kb->telex_raw = false;
		lv_textarea_add_text(kb->field, " ");
	}
}

// ---------------------------------------------------------------------------
// the key preview
// ---------------------------------------------------------------------------

static void kb_preview_hide(keyboard_t *kb) {
	if (kb->preview) {
		lv_obj_set_hidden(kb->preview, true);
	}
}

static void kb_preview_show(keyboard_t *kb, lv_obj_t *key, const char *text) {
	if (!kb->preview || !key || !text || !text[0]) {
		return;
	}

	lv_label_set_text(kb->preview_label, text);
	lv_obj_set_hidden(kb->preview, false);
	lv_obj_move_foreground(kb->preview);

	// Centred over the key and sitting just above it, clamped to the host so
	// the outermost keys' bubbles stay fully on screen.
	lv_obj_update_layout(kb->preview);
	int w = lv_obj_get_width(kb->preview);
	int h = lv_obj_get_height(kb->preview);

	lv_area_t coords;
	lv_obj_get_coords(key, &coords);

	lv_area_t host_coords;
	lv_obj_get_coords(kb->host, &host_coords);

	int x = (coords.x1 + coords.x2) / 2 - w / 2 - host_coords.x1;
	int right_limit = lv_obj_get_width(kb->host) - w - 2;
	if (x > right_limit) {
		x = right_limit;
	}
	if (x < 2) {
		x = 2;
	}
	lv_obj_set_pos(kb->preview, x, coords.y1 - host_coords.y1 - h - 6);
}

static void kb_preview_cb(lv_event_t *e) {
	key_ref_t *ref = lv_event_get_user_data(e);
	if (!ref) {
		return;
	}
	keyboard_t *kb = ref->kb;

	if (lv_event_get_code(e) != LV_EVENT_PRESSED) {
		kb_preview_hide(kb);
		return;
	}
	if (ref->index < 0 || ref->index >= ref->kb->key_count) {
		return;
	}
	kb_preview_show(kb, kb->letter_btn[ref->index], lv_label_get_text(kb->letter_label[ref->index]));
}

// ---------------------------------------------------------------------------
// accented letters
//
// Holding a letter opens a strip of its accented forms above the key, as on a
// phone: the finger slides along it, the cell under it lights up, and letting
// go writes that letter. The strip opens with the cell nearest the finger lit,
// so a hold and release without sliding writes the first form offered there.
// ---------------------------------------------------------------------------

#define KB_VARIANT_PAD 6

// The key the strip was opened from. While it is open a slide along the strip
// must not scroll whatever page holds the keyboard.
static void kb_variant_hold(lv_obj_t *key, bool holding) {
	lv_obj_set_scroll_chain_hor(key, !holding);
	lv_obj_set_scroll_chain_ver(key, !holding);
}

static void kb_variants_close(keyboard_t *kb) {
	if (kb->variants) {
		lv_obj_set_hidden(kb->variants, true);
	}
	if (kb->variant_sel >= 0 && kb->variant_btn) {
		kb_variant_hold(kb->variant_btn, false);
	}
	kb->variant_btn = NULL;
	kb->variant_sel = -1;
}

static void kb_variants_paint(keyboard_t *kb) {
	for (int i = 0; i < kb->variant_count; i++) {
		bool on = i == kb->variant_sel;
		if (on) {
			lv_obj_set_style_bg_color(kb->variant_cell[i], theme()->accent, 0);
			lv_obj_set_style_bg_opa(kb->variant_cell[i], LV_OPA_COVER, 0);
			lv_obj_set_style_text_color(kb->variant_label[i], theme_on_accent(), 0);
		} else {
			lv_obj_set_style_bg_opa(kb->variant_cell[i], LV_OPA_TRANSP, 0);
			lv_obj_set_style_text_color(kb->variant_label[i], theme()->text_primary, 0);
		}
	}
}

// The cell under screen x, clamped to the ends of the strip.
static int kb_variant_at(keyboard_t *kb, int32_t x) {
	lv_area_t first, last;
	lv_obj_get_coords(kb->variant_cell[0], &first);
	lv_obj_get_coords(kb->variant_cell[kb->variant_count - 1], &last);
	if (x <= first.x2) {
		return 0;
	}
	if (x >= last.x1) {
		return kb->variant_count - 1;
	}
	int pitch = lv_area_get_width(&first) + KB_VARIANT_PAD;
	int at = (int)(x - first.x1) / pitch;
	return at < 0 ? 0 : (at >= kb->variant_count ? kb->variant_count - 1 : at);
}

static void kb_variants_open(keyboard_t *kb, lv_obj_t *key, const char *cap) {
	int count = kblayout_variant_count(cap);
	if (!kb->variants || count <= 0) {
		return;
	}
	if (count > KB_LAYOUT_MAX_VARIANTS) {
		count = KB_LAYOUT_MAX_VARIANTS;
	}
	snprintf(kb->variant_key, sizeof(kb->variant_key), "%s", cap);
	kb->variant_count = count;
	for (int i = 0; i < KB_LAYOUT_MAX_VARIANTS; i++) {
		if (i < count) {
			lv_label_set_text(kb->variant_label[i], kblayout_variant(cap, i));
			lv_obj_set_hidden(kb->variant_cell[i], false);
		} else {
			lv_obj_set_hidden(kb->variant_cell[i], true);
		}
	}

	kb_preview_hide(kb);
	lv_obj_set_hidden(kb->variants, false);
	lv_obj_move_foreground(kb->variants);
	lv_obj_update_layout(kb->variants);

	// The first cell over the key, the strip running on towards the middle of
	// the screen, and the whole of it kept inside the host.
	int w = lv_obj_get_width(kb->variants);
	int h = lv_obj_get_height(kb->variants);
	int cell_w = lv_obj_get_width(kb->variant_cell[0]);

	lv_area_t coords;
	lv_obj_get_coords(key, &coords);
	lv_area_t host_coords;
	lv_obj_get_coords(kb->host, &host_coords);
	int host_w = lv_obj_get_width(kb->host);
	int key_x = (coords.x1 + coords.x2) / 2 - host_coords.x1;

	int x;
	if (key_x < host_w / 2) {
		x = key_x - cell_w / 2 - KB_VARIANT_PAD;
	} else {
		x = key_x + cell_w / 2 + KB_VARIANT_PAD - w;
	}
	if (x > host_w - w - 2) {
		x = host_w - w - 2;
	}
	if (x < 2) {
		x = 2;
	}
	lv_obj_set_pos(kb->variants, x, coords.y1 - host_coords.y1 - h - 6);
	lv_obj_update_layout(kb->variants);

	kb->variant_sel = kb_variant_at(kb, (coords.x1 + coords.x2) / 2);
	kb->variant_btn = key;
	kb_variant_hold(key, true);
	kb->variant_swallow = true;
	kb_variants_paint(kb);
}

static void kb_variants_cb(lv_event_t *e) {
	key_ref_t *ref = lv_event_get_user_data(e);
	if (!ref || !ref->kb) {
		return;
	}
	keyboard_t *kb = ref->kb;
	lv_event_code_t code = lv_event_get_code(e);

	if (code == LV_EVENT_PRESSED) {
		kb->variant_swallow = false; // a fresh press, whatever the last one left
		return;
	}
	if (code == LV_EVENT_LONG_PRESSED) {
		if (kb->symbols || ref->index < 0 || ref->index >= kb->key_count) {
			return;
		}
		kb_variants_open(kb, kb->letter_btn[ref->index], lv_label_get_text(kb->letter_label[ref->index]));
		return;
	}
	if (kb->variant_sel < 0) {
		return;
	}

	lv_indev_t *indev = lv_indev_active();
	if (code == LV_EVENT_PRESSING) {
		if (indev) {
			lv_point_t point;
			lv_indev_get_point(indev, &point);
			int sel = kb_variant_at(kb, point.x);
			if (sel != kb->variant_sel) {
				kb->variant_sel = sel;
				kb_variants_paint(kb);
			}
		}
		return;
	}
	if (code == LV_EVENT_RELEASED && kb->field) {
		kb_type(kb, kblayout_variant(kb->variant_key, kb->variant_sel));
	}
	kb_variants_close(kb); // RELEASED or PRESS_LOST
}

// ---------------------------------------------------------------------------
// construction
// ---------------------------------------------------------------------------

static lv_obj_t *kb_make_row(lv_obj_t *parent, int height) {
	lv_obj_t *row = lv_obj_create(parent);
	lv_obj_set_size(row, lv_pct(100), height);
	lv_obj_set_style_bg_opa(row, 0, 0);
	lv_obj_set_style_border_width(row, 0, 0);
	// Each key's Liquid Glass rim is an outline drawn just outside the key box,
	// and the row clips children to its own box. The row is exactly as wide as
	// its keys, so the first and last key's outer rims were cut. Inset the row
	// 2px: the keys flex to fill, so they only shrink by a hair while the outer
	// rims land inside the clip and close into full rounded rectangles.
	lv_obj_set_style_pad_all(row, 2, 0);
	lv_obj_set_style_pad_gap(row, 6, 0);
	lv_obj_set_scrollable(row, false);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	return row;
}

static lv_obj_t *kb_make_key(lv_obj_t *row, int width, lv_event_cb_t cb, void *user) {
	lv_obj_t *btn = lv_btn_create(row);
	if (width > 0) {
		lv_obj_set_size(btn, width, lv_pct(100));
	} else {
		lv_obj_set_height(btn, lv_pct(100));
		lv_obj_set_flex_grow(btn, 1);
	}
	lv_obj_add_style(btn, &theme_style_card, 0);
	lv_obj_add_style(btn, &theme_style_card_pressed, LV_STATE_PRESSED);
	lv_obj_set_style_radius(btn, 10, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_set_style_shadow_width(btn, 2, 0);
	lv_obj_set_style_shadow_opa(btn, LV_OPA_20, 0);
	lv_obj_set_style_shadow_color(btn, lv_color_black(), 0);
	lv_obj_set_style_shadow_offset_y(btn, 1, 0);
	lv_obj_set_style_pad_all(btn, 0, 0);
	if (cb) {
		lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user);
	}
	return btn;
}

static lv_obj_t *kb_key_label(lv_obj_t *btn) {
	lv_obj_t *label = lv_label_create(btn);
	lv_obj_add_style(label, &theme_style_text, 0);
	lv_obj_set_style_text_font(label, &font_ui_26, 0);
	lv_obj_center(label);
	return label;
}

static lv_obj_t *kb_key_icon(lv_obj_t *btn, const lv_image_dsc_t *glyph) {
	lv_obj_t *icon = lv_image_create(btn);
	lv_image_set_src(icon, glyph);
	lv_obj_add_style(icon, &theme_style_icon, 0);
	lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
	lv_obj_center(icon);
	return icon;
}

// The search icon is 34 px, taller than the 26 px keys on the V1's compact
// T9 keyboard. Fit accept icons to short rows only when needed; full-size
// keyboards keep their original icon.
static void kb_fit_accept_icon(keyboard_t *kb, lv_obj_t *icon, const lv_image_dsc_t *glyph) {
	if (!kb || !icon || !glyph) {
		return;
	}

	int source_w = (int)glyph->header.w;
	int source_h = (int)glyph->header.h;
	int source_side = LV_MAX(source_w, source_h);
	int box_side = kb->row_h - 6;
	if (source_side <= 0 || box_side <= 0) {
		return;
	}
	if (source_side <= box_side) {
		lv_obj_set_size(icon, source_w, source_h);
		lv_image_set_inner_align(icon, LV_IMAGE_ALIGN_CENTER);
		lv_image_set_scale(icon, LV_SCALE_NONE);
		lv_obj_center(icon);
		return;
	}

	lv_obj_set_size(icon, LV_MAX(1, source_w * box_side / source_side),
					LV_MAX(1, source_h * box_side / source_side));
	lv_image_set_inner_align(icon, LV_IMAGE_ALIGN_CENTER);
	lv_image_set_scale(icon, (uint32_t)(LV_SCALE_NONE * box_side / source_side));
	lv_obj_center(icon);
}

static void kb_style_key(lv_obj_t *btn, bool flat) {
	if (flat) {
		lv_obj_set_style_radius(btn, 0, 0);
		lv_obj_set_style_radius(btn, 0, LV_STATE_PRESSED);
		lv_obj_set_style_shadow_width(btn, 0, 0);
		lv_obj_set_style_shadow_opa(btn, LV_OPA_TRANSP, 0);
		lv_obj_set_style_outline_width(btn, 0, 0);
		lv_obj_set_style_outline_width(btn, 0, LV_STATE_PRESSED);
		lv_obj_set_style_bg_grad_dir(btn, LV_GRAD_DIR_NONE, 0);
	} else {
		lv_obj_set_style_radius(btn, 10, 0);
		lv_obj_remove_local_style_prop(btn, LV_STYLE_RADIUS, LV_STATE_PRESSED);
		lv_obj_set_style_shadow_width(btn, 2, 0);
		lv_obj_set_style_shadow_opa(btn, LV_OPA_20, 0);
		lv_obj_remove_local_style_prop(btn, LV_STYLE_OUTLINE_WIDTH, 0);
		lv_obj_remove_local_style_prop(btn, LV_STYLE_OUTLINE_WIDTH, LV_STATE_PRESSED);
		lv_obj_remove_local_style_prop(btn, LV_STYLE_BG_GRAD_DIR, 0);
	}
}

static void kb_style_panel_rows(lv_obj_t *panel, bool flat, int row_h, int rem, int gap) {
	if (!panel) {
		return;
	}
	lv_obj_set_style_pad_gap(panel, flat ? gap : 7, 0);
	lv_obj_set_flex_align(panel, flat ? LV_FLEX_ALIGN_START : LV_FLEX_ALIGN_SPACE_EVENLY,
						  LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	uint32_t row_count = lv_obj_get_child_count(panel);
	for (uint32_t r = 0; r < row_count; r++) {
		lv_obj_t *row = lv_obj_get_child(panel, (int32_t)r);
		int h = flat ? (row_h + ((int)r < rem ? 1 : 0)) : row_h;
		lv_obj_set_height(row, h);
		lv_obj_set_style_pad_all(row, flat ? 0 : 2, 0);
		lv_obj_set_style_pad_gap(row, flat ? gap : 6, 0);

		uint32_t key_count = lv_obj_get_child_count(row);
		for (uint32_t k = 0; k < key_count; k++) {
			kb_style_key(lv_obj_get_child(row, (int32_t)k), flat);
		}
	}
}

static void kb_style_popup(lv_obj_t *popup, bool flat, lv_color_t border) {
	if (!popup) {
		return;
	}
	if (flat) {
		lv_obj_set_style_radius(popup, 0, 0);
		lv_obj_set_style_shadow_width(popup, 0, 0);
		lv_obj_set_style_shadow_opa(popup, LV_OPA_TRANSP, 0);
		lv_obj_set_style_outline_width(popup, 0, 0);
		lv_obj_set_style_bg_grad_dir(popup, LV_GRAD_DIR_NONE, 0);
		lv_obj_set_style_border_width(popup, 1, 0);
		lv_obj_set_style_border_color(popup, border, 0);
		lv_obj_set_style_border_opa(popup, LV_OPA_COVER, 0);
	} else {
		lv_obj_set_style_radius(popup, 12, 0);
		lv_obj_set_style_shadow_width(popup, 14, 0);
		lv_obj_set_style_shadow_opa(popup, LV_OPA_30, 0);
		lv_obj_set_style_border_width(popup, 0, 0);
		lv_obj_remove_local_style_prop(popup, LV_STYLE_OUTLINE_WIDTH, 0);
		lv_obj_remove_local_style_prop(popup, LV_STYLE_BG_GRAD_DIR, 0);
	}
}

static void kb_apply_style(keyboard_t *kb, bool flat) {
	if (!kb || !kb->tray) {
		return;
	}

	int gap = kb->width < 320 ? 1 : 2;
	int avail_h = flat ? LV_MAX(4, kb->height - 4 * gap) : (kb->height - 16 - 3 * 7);
	int row_h = avail_h / 4;
	int rem = flat ? (avail_h - 4 * row_h) : 0;
	lv_color_t tray_col = kb_tray_color(flat);

	kb->row_h = row_h;

	lv_obj_set_style_bg_color(kb->tray, tray_col, 0);
	lv_obj_set_style_bg_opa(kb->tray, kb_tray_opa(), 0);
	if (flat) {
		lv_obj_set_style_pad_top(kb->tray, gap, 0);
		lv_obj_set_style_pad_bottom(kb->tray, 0, 0);
		lv_obj_set_style_pad_left(kb->tray, 0, 0);
		lv_obj_set_style_pad_right(kb->tray, 0, 0);
		lv_obj_set_style_pad_gap(kb->tray, 0, 0);
	} else {
		lv_obj_set_style_pad_all(kb->tray, 8, 0);
		lv_obj_set_style_pad_gap(kb->tray, 7, 0);
	}

	kb_style_panel_rows(kb->qwerty, flat, row_h, rem, gap);
	kb_style_panel_rows(kb->t9, flat, row_h, rem, gap);

	kb_style_popup(kb->preview, flat, tray_col);
	kb_style_popup(kb->variants, flat, tray_col);
	for (int i = 0; i < KB_LAYOUT_MAX_VARIANTS; i++) {
		if (kb->variant_cell[i]) {
			lv_obj_set_style_radius(kb->variant_cell[i], flat ? 0 : 8, 0);
		}
	}

	kb_fit_accept_icon(kb, kb->accept_glyph, kb->accept_icon);
	kb_fit_accept_icon(kb, kb->t9_accept_glyph, kb->accept_icon);
	kb_refresh_caps(kb);
}

// Letter keys carry the preview bubble; the control keys (shift, delete, 123,
// space, accept) do not, exactly like a phone keyboard.
static void kb_attach_preview(lv_obj_t *btn, key_ref_t *ref) {
	lv_obj_add_event_cb(btn, kb_preview_cb, LV_EVENT_PRESSED, ref);
	lv_obj_add_event_cb(btn, kb_preview_cb, LV_EVENT_RELEASED, ref);
	lv_obj_add_event_cb(btn, kb_preview_cb, LV_EVENT_PRESS_LOST, ref);
}

// The accent bits, the tray and every caret re-read the palette after a
// theme/colour switch, for every keyboard and every field that exists.
static void kb_refresh_theme(void) {
	bool flat = kb_is_flat();
	lv_color_t tray_col = kb_tray_color(flat);
	for (keyboard_t *kb = kb_list; kb; kb = kb->next) {
		if (kb->accept_btn) {
			lv_obj_set_style_bg_color(kb->accept_btn, theme()->accent, 0);
		}
		if (kb->t9_accept_btn) {
			lv_obj_set_style_bg_color(kb->t9_accept_btn, theme()->accent, 0);
		}
		if (kb->tray) {
			lv_obj_set_style_bg_color(kb->tray, tray_col, 0);
			lv_obj_set_style_bg_opa(kb->tray, kb_tray_opa(), 0);
		}
		if (flat) {
			if (kb->preview) {
				lv_obj_set_style_border_color(kb->preview, tray_col, 0);
			}
			if (kb->variants) {
				lv_obj_set_style_border_color(kb->variants, tray_col, 0);
			}
		}
		kb_refresh_caps(kb);
	}

	for (int i = 0; i < caret_field_count; i++) {
		keyboard_style_caret(caret_fields[i]);
	}
}

keyboard_t *keyboard_create(lv_obj_t *parent, int width, int height, lv_obj_t *field,
							const lv_image_dsc_t *accept_icon, const char *accept_text, lv_event_cb_t on_accept,
							void *user) {
	// A 316 px keyboard is almost the whole V1 screen. Compact callers request
	// 144 px explicitly so their result lists can size around it; this clamp is
	// the safety net for any dialog which still passes the regular constant.
	if (width < 320 && height > 144) {
		height = 144;
	}

	keyboard_t *kb = calloc(1, sizeof(*kb));
	if (!kb) {
		return NULL;
	}
	kb->field = field;
	kb->host = parent;
	kb->width = width;
	kb->height = height;
	kb->accept_icon = accept_icon;

	bool flat = kb_is_flat();

	kb->tray = lv_obj_create(parent);
	lv_obj_set_size(kb->tray, width, height);
	lv_obj_align(kb->tray, LV_ALIGN_BOTTOM_MID, 0, 0);
	lv_obj_set_style_bg_color(kb->tray, kb_tray_color(flat), 0);
	lv_obj_set_style_bg_opa(kb->tray, kb_tray_opa(), 0);
	lv_obj_set_style_border_width(kb->tray, 0, 0);
	lv_obj_set_style_radius(kb->tray, 0, 0);
	lv_obj_set_style_pad_all(kb->tray, 8, 0);
	lv_obj_set_style_pad_gap(kb->tray, 7, 0);
	lv_obj_set_scrollable(kb->tray, false);
	lv_obj_set_flex_flow(kb->tray, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(kb->tray, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	int row_h = (height - 16 - 3 * 7) / 4;
	int key_w = (width - 16 - 9 * 6) / 10;
	int wide_key_w = width < 320 ? 44 : 84;
	int index = 0;

	kb->row_h = row_h;
	kb->wide_key_w = wide_key_w;

	// The two panels, stacked inside the tray: QWERTY and T9. Only one stays
	// visible (keyboard_refresh_type), and every keyboard in the player
	// switches together when the setting changes.
	kb->qwerty = lv_obj_create(kb->tray);
	lv_obj_set_size(kb->qwerty, lv_pct(100), lv_pct(100));
	lv_obj_set_style_bg_opa(kb->qwerty, 0, 0);
	lv_obj_set_style_border_width(kb->qwerty, 0, 0);
	lv_obj_set_style_pad_all(kb->qwerty, 0, 0);
	lv_obj_set_style_pad_gap(kb->qwerty, 7, 0);
	lv_obj_set_scrollable(kb->qwerty, false);
	lv_obj_set_flex_flow(kb->qwerty, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(kb->qwerty, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	// One key_ref per letter, inside this instance: they live exactly as long
	// as the keyboard they belong to, and no two keyboards can share them.
	//
	// The keys are made once, as many as the widest alphabet needs, and every
	// one of them grows to fill its row: a row of twelve Cyrillic keys and a
	// row of ten Latin ones then come out at the widths their own rows allow,
	// with nothing to compute. kb_apply_layout() below is what puts each key
	// into a row and gives it its letter.
	kb->rows[0] = kb_make_row(kb->qwerty, row_h);
	kb->rows[1] = kb_make_row(kb->qwerty, row_h);
	kb->rows[2] = kb_make_row(kb->qwerty, row_h);

	kb->shift_btn = kb_make_key(kb->rows[2], key_w + 14, kb_shift_cb, kb);
	kb->shift_icon = kb_key_icon(kb->shift_btn, &icon_shift);

	for (index = 0; index < KB_MAX_KEYS; index++) {
		kb->refs[index].kb = kb;
		kb->refs[index].index = index;
		kb->letter_btn[index] = kb_make_key(kb->rows[0], 0, kb_letter_cb, &kb->refs[index]);
		kb->letter_label[index] = kb_key_label(kb->letter_btn[index]);
		kb_attach_preview(kb->letter_btn[index], &kb->refs[index]);
		lv_obj_add_event_cb(kb->letter_btn[index], kb_variants_cb, LV_EVENT_PRESSED, &kb->refs[index]);
		lv_obj_add_event_cb(kb->letter_btn[index], kb_variants_cb, LV_EVENT_LONG_PRESSED, &kb->refs[index]);
		lv_obj_add_event_cb(kb->letter_btn[index], kb_variants_cb, LV_EVENT_PRESSING, &kb->refs[index]);
		lv_obj_add_event_cb(kb->letter_btn[index], kb_variants_cb, LV_EVENT_RELEASED, &kb->refs[index]);
		lv_obj_add_event_cb(kb->letter_btn[index], kb_variants_cb, LV_EVENT_PRESS_LOST, &kb->refs[index]);
	}

	lv_obj_t *row4 = kb_make_row(kb->qwerty, row_h);
	lv_obj_t *mode = kb_make_key(row4, wide_key_w, kb_mode_cb, kb);
	kb->mode_label = kb_key_label(mode);
	// Held rather than tapped, the same key also offers the other alphabets in use.
	lv_obj_add_event_cb(mode, kb_layouts_cb, LV_EVENT_LONG_PRESSED, kb);
	// Globe key immediately left of Space: opens quick menu for keyboard type,
	// key style (flat square / rounded) and language layout.
	lv_obj_t *globe = kb_make_key(row4, key_w + 14, kb_globe_cb, kb);
	kb_key_icon(globe, &icon_radio_language_glyph);
	lv_obj_t *space = kb_make_key(row4, 0, kb_space_cb, kb); // grows
	kb_key_icon(space, &icon_space);
	// Backspace sits on row 2 directly next to M (same width as Shift),
	// pinned at the end of row 2 by kb_apply_layout().
	kb->delete_btn = kb_make_key(kb->rows[2], key_w + 14, kb_delete_cb, kb);
	kb_key_icon(kb->delete_btn, &icon_delete);
	// Holding delete keeps deleting.
	lv_obj_add_event_cb(kb->delete_btn, kb_delete_cb, LV_EVENT_LONG_PRESSED_REPEAT, kb);
	kb->accept_btn = kb_make_key(row4, wide_key_w, on_accept, user);
	lv_obj_set_style_bg_color(kb->accept_btn, theme()->accent, 0);
	if (accept_icon) {
		lv_obj_t *glyph = kb_key_icon(kb->accept_btn, accept_icon);
		kb->accept_glyph = glyph;
		kb_fit_accept_icon(kb, glyph, accept_icon);
		lv_obj_set_style_image_recolor(glyph, theme_on_accent(), 0);
	} else {
		lv_obj_t *label = kb_key_label(kb->accept_btn);
		lv_label_set_text(label, tr(accept_text ? accept_text : "ok"));
		lv_obj_set_style_text_color(label, theme_on_accent(), 0);
	}

	// --- the T9 panel ---
	// Four rows like the QWERTY: 1-2-3 / 4-5-6 / 7-8-9 / mode, shift, space,
	// delete, accept. In number mode the digit is the first step of its key's
	// cycle; in letter mode punctuation lives on the 1.
	kb->t9 = lv_obj_create(kb->tray);
	lv_obj_set_size(kb->t9, lv_pct(100), lv_pct(100));
	lv_obj_set_style_bg_opa(kb->t9, 0, 0);
	lv_obj_set_style_border_width(kb->t9, 0, 0);
	lv_obj_set_style_pad_all(kb->t9, 0, 0);
	lv_obj_set_style_pad_gap(kb->t9, 7, 0);
	lv_obj_set_scrollable(kb->t9, false);
	lv_obj_set_flex_flow(kb->t9, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(kb->t9, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	kb->t9_last_key = -1;
	for (int r = 0; r < 3; r++) {
		lv_obj_t *trow = kb_make_row(kb->t9, row_h);
		for (int c = 0; c < 3; c++) {
			int k = r * 3 + c;
			kb->t9_refs[k].kb = kb;
			kb->t9_refs[k].index = k;
			lv_obj_t *btn = kb_make_key(trow, 0, kb_t9_key_cb, &kb->t9_refs[k]);
			kb->t9_label[k] = lv_label_create(btn);
			lv_obj_add_style(kb->t9_label[k], &theme_style_text, 0);
			lv_obj_set_style_text_font(kb->t9_label[k], &font_ui_20, 0);
			lv_obj_set_style_text_align(kb->t9_label[k], LV_TEXT_ALIGN_CENTER, 0);
			lv_obj_center(kb->t9_label[k]);
		}
	}
	lv_obj_t *t9_row4 = kb_make_row(kb->t9, row_h);
	// The mode switch, always first: "123" in letter mode, "abc" in number mode.
	lv_obj_t *t9_mode = kb_make_key(t9_row4, wide_key_w, kb_t9_mode_cb, kb);
	kb->t9_mode_label = kb_key_label(t9_mode);
	lv_obj_add_event_cb(t9_mode, kb_layouts_cb, LV_EVENT_LONG_PRESSED, kb);
	kb->t9_shift_btn = kb_make_key(t9_row4, key_w + 14, kb_t9_shift_cb, kb);
	kb->t9_shift_icon = kb_key_icon(kb->t9_shift_btn, &icon_shift);
	// Space exists in both modes; the 0 stays on the 9 key's cycle, where the
	// number table puts it.
	// Space and backspace share the middle of the row, the same split as the
	// QWERTY panel.
	lv_obj_t *t9_globe = kb_make_key(t9_row4, key_w + 6, kb_globe_cb, kb);
	kb_key_icon(t9_globe, &icon_radio_language_glyph);
	lv_obj_t *t9_space = kb_make_key(t9_row4, 0, kb_t9_space_cb, kb); // grows
	kb_key_icon(t9_space, &icon_space);
	lv_obj_t *t9_del = kb_make_key(t9_row4, 0, kb_delete_cb, kb);
	kb_key_icon(t9_del, &icon_delete);
	lv_obj_add_event_cb(t9_del, kb_delete_cb, LV_EVENT_LONG_PRESSED_REPEAT, kb);
	kb->t9_accept_btn = kb_make_key(t9_row4, wide_key_w, on_accept, user);
	lv_obj_set_style_bg_color(kb->t9_accept_btn, theme()->accent, 0);
	if (accept_icon) {
		lv_obj_t *glyph = kb_key_icon(kb->t9_accept_btn, accept_icon);
		kb->t9_accept_glyph = glyph;
		kb_fit_accept_icon(kb, glyph, accept_icon);
		lv_obj_set_style_image_recolor(glyph, theme_on_accent(), 0);
	} else {
		lv_obj_t *label = kb_key_label(kb->t9_accept_btn);
		lv_label_set_text(label, tr(accept_text ? accept_text : "ok"));
		lv_obj_set_style_text_color(label, theme_on_accent(), 0);
	}

	// The pause that commits a multitap character. Paused until something is
	// typed.
	kb->t9_timer = lv_timer_create(kb_t9_timer_cb, KB_T9_COMMIT_MS, kb);
	lv_timer_pause(kb->t9_timer);

	// One of the two panels is hidden, per the setting.
	if (config_get_int("other", "keyboard_t9", 0) != 0) {
		lv_obj_set_hidden(kb->qwerty, true);
	} else {
		lv_obj_set_hidden(kb->t9, true);
	}

	// The preview bubble lives above the keyboard, on the page itself, so it
	// can overhang the top row.
	kb->preview = lv_obj_create(parent);
	lv_obj_set_size(kb->preview, key_w + 22, row_h + 12);
	lv_obj_add_style(kb->preview, &theme_style_card, 0);
	lv_obj_set_style_radius(kb->preview, 12, 0);
	lv_obj_set_style_border_width(kb->preview, 0, 0);
	lv_obj_set_style_shadow_width(kb->preview, 14, 0);
	lv_obj_set_style_shadow_opa(kb->preview, LV_OPA_30, 0);
	lv_obj_set_style_shadow_color(kb->preview, lv_color_black(), 0);
	lv_obj_set_style_shadow_offset_y(kb->preview, 3, 0);
	lv_obj_set_style_pad_all(kb->preview, 0, 0);
	lv_obj_set_scrollable(kb->preview, false);
	lv_obj_set_clickable(kb->preview, false);
	lv_obj_set_hidden(kb->preview, true);

	kb->preview_label = lv_label_create(kb->preview);
	lv_obj_add_style(kb->preview_label, &theme_style_text, 0);
	lv_obj_set_style_text_font(kb->preview_label, &font_ui_32, 0);
	lv_obj_center(kb->preview_label);

	// The accented-letter strip, beside the bubble and in the same style: one
	// cell per letter, as wide as a key.
	kb->variant_sel = -1;
	kb->variants = lv_obj_create(parent);
	lv_obj_set_size(kb->variants, LV_SIZE_CONTENT, row_h + 12);
	lv_obj_add_style(kb->variants, &theme_style_card, 0);
	lv_obj_set_style_radius(kb->variants, 12, 0);
	lv_obj_set_style_border_width(kb->variants, 0, 0);
	lv_obj_set_style_shadow_width(kb->variants, 14, 0);
	lv_obj_set_style_shadow_opa(kb->variants, LV_OPA_30, 0);
	lv_obj_set_style_shadow_color(kb->variants, lv_color_black(), 0);
	lv_obj_set_style_shadow_offset_y(kb->variants, 3, 0);
	lv_obj_set_style_pad_all(kb->variants, KB_VARIANT_PAD, 0);
	lv_obj_set_style_pad_gap(kb->variants, KB_VARIANT_PAD, 0);
	lv_obj_set_flex_flow(kb->variants, LV_FLEX_FLOW_ROW);
	lv_obj_set_scrollable(kb->variants, false);
	lv_obj_set_clickable(kb->variants, false);
	lv_obj_set_hidden(kb->variants, true);
	for (int i = 0; i < KB_LAYOUT_MAX_VARIANTS; i++) {
		kb->variant_cell[i] = lv_obj_create(kb->variants);
		lv_obj_set_size(kb->variant_cell[i], key_w, lv_pct(100));
		lv_obj_set_style_radius(kb->variant_cell[i], 8, 0);
		lv_obj_set_style_border_width(kb->variant_cell[i], 0, 0);
		lv_obj_set_style_bg_opa(kb->variant_cell[i], LV_OPA_TRANSP, 0);
		lv_obj_set_style_pad_all(kb->variant_cell[i], 0, 0);
		lv_obj_set_scrollable(kb->variant_cell[i], false);
		lv_obj_set_clickable(kb->variant_cell[i], false);

		kb->variant_label[i] = lv_label_create(kb->variant_cell[i]);
		lv_obj_add_style(kb->variant_label[i], &theme_style_text, 0);
		lv_obj_set_style_text_font(kb->variant_label[i], &font_ui_28, 0);
		lv_obj_center(kb->variant_label[i]);
	}

	kb->next = kb_list;
	kb_list = kb;
	kb_register_refresh();

	kb->layout = kblayout_default();
	kb_apply_layout(kb);
	if (flat) {
		kb_apply_style(kb, true);
	}

	// Leaving the page puts the alphabet back to the default. That is what
	// makes a layout picked from the "123" key temporary: it lasts as long as
	// the typing that asked for it and no longer, even on the pages that keep
	// their text between visits.
	lv_obj_t *screen = lv_obj_get_screen(kb->tray);
	if (screen) {
		lv_obj_add_event_cb(screen, kb_screen_left_cb, LV_EVENT_SCREEN_UNLOADED, kb);
	}
	return kb;
}

lv_obj_t *keyboard_obj(keyboard_t *kb) { return kb ? kb->tray : NULL; }

// The word on the accept key, measured in the font it is drawn in, and the
// air left either side of it. The shared key is 44 px wide on the compact
// tray, which "ok" fits and a longer word does not: the notes page's
// "create" hung out of its key on both sides. A fixed width cannot answer it,
// because the word is drawn at whatever the text-size setting maps 26 to.
#define KB_ACCEPT_TEXT_PAD 6

void keyboard_fit_accept_text(keyboard_t *kb) {
	if (!kb || !kb->accept_btn || !kb->t9_accept_btn) {
		return;
	}

	// The label is the key's one text child. An accept icon has none, and is
	// already fitted to its row (kb_fit_accept_icon).
	lv_obj_t *label = NULL;
	for (uint32_t i = 0; i < lv_obj_get_child_count(kb->accept_btn); i++) {
		lv_obj_t *child = lv_obj_get_child(kb->accept_btn, i);
		if (lv_obj_check_type(child, &lv_label_class)) {
			label = child;
			break;
		}
	}
	if (!label) {
		return;
	}

	lv_point_t size;
	lv_text_get_size(&size, lv_label_get_text(label), lv_obj_get_style_text_font(label, LV_PART_MAIN),
			lv_obj_get_style_text_letter_space(label, LV_PART_MAIN), 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
	int width = LV_MAX(kb->wide_key_w, (int)size.x + 2 * KB_ACCEPT_TEXT_PAD);

	// The space and delete keys on the same row grow to fill what is left of
	// it, so widening the accept key costs them the difference and nothing
	// else moves. Both panels carry the same word, so both are widened.
	lv_obj_set_width(kb->accept_btn, width);
	lv_obj_set_width(kb->t9_accept_btn, width);
}

void keyboard_set_visible(keyboard_t *kb, bool visible) {
	if (!kb || !kb->tray) {
		return;
	}
	if (visible) {
		lv_obj_set_hidden(kb->tray, false);
	} else {
		lv_obj_set_hidden(kb->tray, true);
		kb_preview_hide(kb);
		kb_variants_close(kb);
	}
}

bool keyboard_is_visible(keyboard_t *kb) { return kb && kb->tray && !lv_obj_is_hidden(kb->tray); }

void keyboard_set_field(keyboard_t *kb, lv_obj_t *field) {
	if (kb) {
		kb->field = field;
	}
}

// The caret is the left border of the CURSOR part, not a block: one accent
// pixel, so thin letter strokes remain legible while it blinks.
#define KB_CARET_WIDTH 1

void keyboard_style_caret(lv_obj_t *field) {
	if (!field) {
		return;
	}

	// Remembered, so the caret can be repainted when the accent changes. The
	// colour below is a local style property on the field, and nothing in
	// LVGL's own repaint knows to come back for it, so without this list the
	// caret keeps the colour it was born with.
	bool known = false;
	for (int i = 0; i < caret_field_count; i++) {
		if (caret_fields[i] == field) {
			known = true;
			break;
		}
	}
	if (!known && caret_field_count < KB_MAX_CARETS) {
		caret_fields[caret_field_count++] = field;
		kb_register_refresh();
	}

	const lv_style_selector_t parts[] = {LV_PART_CURSOR, LV_PART_CURSOR | LV_STATE_FOCUSED};
	for (unsigned i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
		lv_obj_set_style_bg_opa(field, LV_OPA_TRANSP, parts[i]);
		lv_obj_set_style_border_side(field, LV_BORDER_SIDE_LEFT, parts[i]);
		lv_obj_set_style_border_color(field, theme()->accent, parts[i]);
		lv_obj_set_style_border_opa(field, LV_OPA_COVER, parts[i]);
		lv_obj_set_style_border_width(field, KB_CARET_WIDTH, parts[i]);
		lv_obj_set_style_anim_duration(field, 900, parts[i]); // a calm blink
	}
}

// ---------------------------------------------------------------------------
// password bullets
//
// MiSans gives U+2022 -- the bullet LVGL substitutes for each character -- the
// width of an ideograph: 1000 units out of 1000 em, holding a dot of 290. At
// 24 px that is a 7 px bullet every 24, so a password reads as a row of
// scattered dots rather than a hidden word.
//
// LVGL draws the bullets as ordinary text, so the fix is negative letter
// spacing on the field: -10 px brings the pitch to 14 and leaves 7 px between
// bullets, the proportions of a system password field.
//
// It cannot be left on permanently: the same style also applies to the
// placeholder, to the plain text shown when the eye is tapped, and to the
// character LVGL leaves readable for a moment after it is typed. So it is
// enabled only while the field really is showing bullets.
#define KB_PASSWORD_LETTER_SPACE (-10)

// The matching caret shift, which would otherwise land on top of the last
// bullet.
//
// LVGL puts the caret at the next character's pitch (lv_label_get_letter_pos,
// which does account for letter spacing) minus its own border. That is right
// for normal text, where a letter's ink fills most of its advance, but a bullet
// is a 7 px dot centred in a 24 px advance, so with spacing at -10 the point
// LVGL picks falls in the middle of the previous bullet's ink.
//
// The gap between two bullets runs from +1.5 to +8.5 of that point, so its
// centre is at -spacing/2. The CURSOR part's left padding is the only lever
// that moves the caret (x1 = position - padding - border), hence the negative
// value: -spacing/2 to reach the centre of the gap, -KB_CARET_WIDTH+1 to
// account for the caret's width rather than putting its left edge there.
//
// Applies only while the bullets are visible, exactly like the letter spacing.
#define KB_PASSWORD_CARET_PAD (KB_PASSWORD_LETTER_SPACE / 2 - KB_CARET_WIDTH + 1)

void keyboard_refresh_password(lv_obj_t *field) {
	if (!field) {
		return;
	}
	const char *text = lv_textarea_get_text(field);
	bool dots = lv_textarea_get_password_mode(field) && text && *text;
	lv_obj_set_style_text_letter_space(field, dots ? KB_PASSWORD_LETTER_SPACE : 0, 0);

	const lv_style_selector_t parts[] = {LV_PART_CURSOR, LV_PART_CURSOR | LV_STATE_FOCUSED};
	for (unsigned i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
		lv_obj_set_style_pad_left(field, dots ? KB_PASSWORD_CARET_PAD : 0, parts[i]);
	}
}

static void kb_password_changed_cb(lv_event_t *e) { keyboard_refresh_password(lv_event_get_target(e)); }

void keyboard_style_password(lv_obj_t *field, uint32_t show_ms) {
	if (!field) {
		return;
	}
	lv_textarea_set_password_mode(field, true);
	lv_textarea_set_password_show_time(field, show_ms);
	// The field goes between empty and non-empty on every key, which is where
	// the letter spacing has to be switched on or off.
	lv_obj_add_event_cb(field, kb_password_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);
	keyboard_refresh_password(field);
}

void keyboard_show_caret(lv_obj_t *field, bool on) {
	if (!field) {
		return;
	}
	// The cursor is the CURSOR part's left border (see keyboard_style_caret),
	// so turning it off means taking that border's opacity to zero.
	const lv_style_selector_t parts[] = {LV_PART_CURSOR, LV_PART_CURSOR | LV_STATE_FOCUSED};
	for (unsigned i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
		lv_obj_set_style_border_opa(field, on ? LV_OPA_COVER : LV_OPA_TRANSP, parts[i]);
	}
}

void keyboard_reset(keyboard_t *kb) {
	if (!kb) {
		return;
	}
	kb->shift = false;
	kb->caps = false;
	kb->symbols = false;
	kb->symbols2 = false;
	kb->telex_raw = false;
	kb->t9_last_key = -1;
	kb->t9_tap = 0;
	kb->t9_numbers = false;
	if (kb->t9_timer) {
		lv_timer_pause(kb->t9_timer);
	}
	// Back to the default alphabet as well: a layout picked from the "123" key
	// is meant to last as long as the typing that asked for it.
	kb->layout = kblayout_default();
	kb_apply_layout(kb);
}

// Applies the layout lists to every live keyboard, after the settings page has
// changed them: pages build their keyboards once at startup, so a change has to
// walk the list rather than wait for a rebuild that never comes.
//
// Every keyboard goes to the default, not only the ones whose layout has left
// the list: the default is the first of the ones in use, so moving another
// layout to the top is a change of default even though nothing left.
void keyboard_refresh_layout(void) {
	kblayout_t now = kblayout_default();
	for (keyboard_t *kb = kb_list; kb; kb = kb->next) {
		if (!kb->rows[0]) {
			continue;
		}
		kb->layout = now;
		kb_apply_layout(kb);
	}
}

// Applies [other] keyboard_t9 to every live keyboard, for the same reason: both
// panels already exist inside each keyboard, so only their visibility changes.
void keyboard_refresh_type(void) {
	bool t9 = config_get_int("other", "keyboard_t9", 0) != 0;
	for (keyboard_t *kb = kb_list; kb; kb = kb->next) {
		if (!kb->qwerty || !kb->t9) {
			continue;
		}
		if (t9) {
			lv_obj_set_hidden(kb->qwerty, true);
			lv_obj_set_hidden(kb->t9, false);
		} else {
			lv_obj_set_hidden(kb->t9, true);
			lv_obj_set_hidden(kb->qwerty, false);
		}
		keyboard_reset(kb);
	}
}

// Applies [other] keyboard_flat to every live keyboard: rounded floating key
// cards when off, flat edge-to-edge square tiles separated by hairline dividers
// when on.
void keyboard_refresh_style(void) {
	bool flat = kb_is_flat();
	for (keyboard_t *kb = kb_list; kb; kb = kb->next) {
		kb_apply_style(kb, flat);
	}
}
