#include "appearance.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lvgl/lvgl.h"

#include "src/gui/board_profile.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/corners.h"
#include "src/gui/shell/gestures.h"
#include "src/gui/shell/iconset.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/main_menu.h"
#include "src/gui/shell/scrolltext.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/gui/shell/topbar.h"
#include "src/gui/settings/bootpicpage.h"
#include "src/gui/settings/glassbgpage.h"
#include "src/gui/shell/glassbg.h"
#include "src/gui/shell/homescreen.h"
#include "src/gui/settings/iconsetpage.h"
#include "src/gui/settings/themefilepage.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"
#include "src/system/core/utils.h"
#include "src/system/device/bootlogo.h"
#include "src/system/device/bootpic.h"
#include "src/system/device/system.h"

lv_obj_t *appearance_screen;

static lv_obj_t *theme_buttons[THEME_KIND_CUSTOM + 1];
static lv_obj_t *custom_tokyo_switch;
static lv_obj_t *original_layout_switch;
// The two rows that name card content: which Themes file Custom wears, and
// which Icons folder the interface draws with. Both open a page of their own
// rather than listing the content here, so both only carry the current name.
static lv_obj_t *custom_theme_value;
static lv_obj_t *iconset_value;

static lv_obj_t *btn_boot[5];		 // Stock / Retrospace / Space / Travelling in space / Custom
static lv_obj_t *boot_picture_value; // the name of the custom picture, on its row
static lv_obj_t *boot_light_value, *boot_light_slider; // splash brightness
static lv_obj_t *btn_clock[4]; // left / centre / right / hidden
static lv_obj_t *btn_accent[THEME_ACCENT_COUNT]; // the coloured circles
static lv_obj_t *btn_custom_accent;
static lv_obj_t *custom_accent_swatch;
static lv_obj_t *custom_accent_hex;
static bool appearance_compact;
static lv_obj_t *tint_toggle;
static lv_obj_t *borders_card, *borders_toggle, *borders_note;
// Liquid Glass only: the background picture row, its dim slider and the note
// under it. Hidden on every other theme (appearance_preview_refresh).
static lv_obj_t *glass_bg_card, *glass_bg_value;
static lv_obj_t *glass_crop_card, *glass_crop_value;
static lv_obj_t *glass_dim_card, *glass_dim_value, *glass_dim_slider;
static lv_obj_t *glass_dim_note;
static lv_obj_t *glass_artwork_card, *glass_artwork_toggle, *glass_artwork_note;
static lv_obj_t *main_menu_icons_toggle;
static lv_obj_t *main_menu_heading_toggle;
static lv_obj_t *main_menu_icons_card, *main_menu_icon_scale_value, *main_menu_icon_scale_slider;
static lv_obj_t *main_menu_books_toggle;
static lv_obj_t *main_menu_browse_toggle;
static lv_obj_t *gesture_map_label;
static lv_obj_t *qp_edge_pill[2]; // 0 = bottom (stock=true), 1 = top (stock=false)
static lv_obj_t *top_swipe_pill[GESTURE_TOP_COUNT]; // 0=EQ, 1=Cover Flow, 2=Quick Panel, 3=Off
static lv_obj_t *hs_swipe_pill[5]; // 0=off, 1=down, 2=right, 3=left, 4=up
static lv_obj_t *swipe_up_home_toggle;
static lv_obj_t *right_edge_player_toggle;
static lv_obj_t *battery_percent_toggle;
static lv_obj_t *rounded_corners_toggle;
static lv_obj_t *rounded_corners_card; // the toggle and, while it is on, the slider under it
static lv_obj_t *corner_radius_value;
static lv_obj_t *corner_radius_slider;
static lv_obj_t *text_size_pill[FONTS_TEXT_COUNT]; // normal / large / small
static lv_obj_t *theme_palette_card;
static lv_obj_t *theme_palette_title;
static lv_obj_t *theme_palette_swatches[8];
static lv_obj_t *function_glyph_card;
static lv_obj_t *function_glyph_icons[4];
static void appearance_preview_refresh(void);
static void glass_bg_show(void);
// The status bar draws the battery either way; this setting is only about the
// number beside it, and is on by default.
static void battery_percent_cb(lv_event_t *e) {
	(void)e;
	bool shown = lv_obj_has_state(battery_percent_toggle, LV_STATE_CHECKED);
	topbar_set_battery_percent(shown);
	config_set_int("screen", "battery_percent", shown ? 1 : 0);
	config_save();
}

// The slider stops on every CORNERS_RADIUS_STEP pixels from CORNERS_RADIUS_MIN to
// CORNERS_RADIUS_MAX, and its position is an index into those, as on the other
// stepped sliders.
#define CORNER_STEPS ((CORNERS_RADIUS_MAX - CORNERS_RADIUS_MIN) / CORNERS_RADIUS_STEP + 1)

// The stop nearest a radius. A value written into the config by hand can fall
// between two stops; the number beside the slider still says what is drawn.
static int corner_step_of(int radius) { return (radius - CORNERS_RADIUS_MIN + CORNERS_RADIUS_STEP / 2) / CORNERS_RADIUS_STEP; }

static void corner_radius_show(void) { lv_label_set_text_fmt(corner_radius_value, "%d px", corners_radius()); }

static void rounded_corners_cb(lv_event_t *e) {
	(void)e;
	bool on = lv_obj_has_state(rounded_corners_toggle, LV_STATE_CHECKED);
	corners_set_enabled(on);
	// How far they round only means something while they are on.
	settingsrow_toggle_slider_expanded(rounded_corners_card, on);
}

static void corner_radius_cb(lv_event_t *e) {
	(void)e;
	corners_set_radius(CORNERS_RADIUS_MIN + (int)lv_slider_get_value(corner_radius_slider) * CORNERS_RADIUS_STEP);
	corner_radius_show();
}

// The accent's hue spread over the backgrounds and cards. theme_set_dynamic_tint
// repaints the interface itself, including this page.
static void dynamic_tint_cb(lv_event_t *e) {
	(void)e;
	theme_set_dynamic_tint(lv_obj_has_state(tint_toggle, LV_STATE_CHECKED));
}

// Hide borders: the borderless glass, every rim in the theme at once.
// theme_set_glass_borders_hidden repaints the interface itself, this page included.
static void hide_borders_cb(lv_event_t *e) {
	(void)e;
	theme_set_glass_borders_hidden(lv_obj_has_state(borders_toggle, LV_STATE_CHECKED));
}

static void main_menu_heading_cb(lv_event_t *e) {
	(void)e;
	main_menu_set_hide_heading(lv_obj_has_state(main_menu_heading_toggle, LV_STATE_CHECKED));
}

static void main_menu_icons_cb(lv_event_t *e) {
	(void)e;
	bool enabled = lv_obj_has_state(main_menu_icons_toggle, LV_STATE_CHECKED);
	main_menu_set_icons_only(enabled);
	settingsrow_toggle_slider_expanded(main_menu_icons_card, enabled);
}

#define MAIN_MENU_ICON_SCALE_MIN 60
#define MAIN_MENU_ICON_SCALE_MAX 110
#define MAIN_MENU_ICON_SCALE_STEP 5
#define MAIN_MENU_ICON_SCALE_STEPS (((MAIN_MENU_ICON_SCALE_MAX - MAIN_MENU_ICON_SCALE_MIN) / MAIN_MENU_ICON_SCALE_STEP) + 1)
static void main_menu_icon_scale_show(void) {
 lv_label_set_text_fmt(main_menu_icon_scale_value, "%d%%", main_menu_icon_scale());
}
static void main_menu_icon_scale_cb(lv_event_t *e) {
 (void)e;
 main_menu_set_icon_scale(MAIN_MENU_ICON_SCALE_MIN + (int)lv_slider_get_value(main_menu_icon_scale_slider) * MAIN_MENU_ICON_SCALE_STEP);
 main_menu_icon_scale_show();
}

static void refresh_gesture_controls(void) {
	bool bottom = gestures_stock();
	if (qp_edge_pill[0]) settingsrow_pill_active(qp_edge_pill[0], bottom);
	if (qp_edge_pill[1]) settingsrow_pill_active(qp_edge_pill[1], !bottom);

	gesture_top_action_t top_choice = gestures_top_action();
	for (int i = 0; i < GESTURE_TOP_COUNT; i++) {
		if (top_swipe_pill[i]) settingsrow_pill_active(top_swipe_pill[i], i == (int)top_choice);
	}

	int hs_dir = homescreen_player_swipe_dir();
	for (int i = 0; i < 5; i++) {
		if (hs_swipe_pill[i]) settingsrow_pill_active(hs_swipe_pill[i], i == hs_dir);
	}

	if (gesture_map_label) {
		static const char *const HS_DIR_KEYS[5] = {
			"appearance_action_off",
			"homescreen_swipe_down",
			"homescreen_swipe_right",
			"homescreen_swipe_left",
			"homescreen_swipe_up",
		};
		static const char *const TOP_ACT_KEYS[GESTURE_TOP_COUNT] = {
			"equaliser",
			"appearance_action_coverflow",
			"appearance_action_quickpanel",
			"appearance_action_off",
		};
		const char *bottom_act = bottom
									 ? tr("appearance_action_quickpanel")
									 : (gestures_swipe_up_home() ? tr("appearance_action_home")
																 : tr("appearance_action_coverflow"));
		const char *top_act = bottom ? tr(TOP_ACT_KEYS[top_choice]) : tr("appearance_action_quickpanel");
		const char *right_act = gestures_right_edge_player() ? tr("appearance_action_player") : tr("appearance_action_off");
		const char *hs_act = tr(HS_DIR_KEYS[(hs_dir >= 0 && hs_dir < 5) ? hs_dir : 0]);
		char buf[384];
		snprintf(buf, sizeof(buf),
				 "\xE2\x86\x91 %s: %s\n"
				 "\xE2\x86\x93 %s: %s\n"
				 "\xE2\x86\x92 %s: %s\n"
				 "\xE2\x86\x90 %s: %s\n"
				 "%s \xE2\x86\x92 %s: %s",
				 tr("appearance_edge_bottom"), bottom_act,
				 tr("appearance_edge_top"), top_act,
				 tr("appearance_edge_left"), tr("appearance_action_back"),
				 tr("appearance_edge_right"), right_act,
				 tr("homescreen_title"), tr("appearance_action_player"), hs_act);
		lv_label_set_text(gesture_map_label, buf);
	}
}

static void qp_edge_pick_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int choice = (int)(intptr_t)lv_event_get_user_data(e);
	gestures_set_stock(choice == 0);
	refresh_gesture_controls();
}

static void top_swipe_pick_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int act = (int)(intptr_t)lv_event_get_user_data(e);
	gestures_set_top_action((gesture_top_action_t)act);
	refresh_gesture_controls();
}

static void hs_swipe_pick_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int dir = (int)(intptr_t)lv_event_get_user_data(e);
	homescreen_set_player_swipe_dir(dir);
	refresh_gesture_controls();
}

static void gesture_controls_reload_cb(lv_event_t *e) {
	(void)e;
	refresh_gesture_controls();
}

static void swipe_up_home_cb(lv_event_t *e) {
	(void)e;
	gestures_set_swipe_up_home(lv_obj_has_state(swipe_up_home_toggle, LV_STATE_CHECKED));
	refresh_gesture_controls();
}

static void right_edge_player_cb(lv_event_t *e) {
	(void)e;
	gestures_set_right_edge_player(lv_obj_has_state(right_edge_player_toggle, LV_STATE_CHECKED));
	refresh_gesture_controls();
}

static void main_menu_books_cb(lv_event_t *e) {
	(void)e;
	main_menu_set_books(lv_obj_has_state(main_menu_books_toggle, LV_STATE_CHECKED));
}

static void main_menu_browse_cb(lv_event_t *e) {
	(void)e;
	main_menu_set_browse(lv_obj_has_state(main_menu_browse_toggle, LV_STATE_CHECKED));
}

static void refresh_text_size_pills(void) {
	int active = fonts_text_size();
	for (int i = 0; i < FONTS_TEXT_COUNT; i++) {
		settingsrow_pill_active(text_size_pill[i], i == active);
	}
}

// Applied at once, on every page: see fonts_set_text_size().
static void text_size_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) {
		return;
	}
	int size = (int)(intptr_t)lv_event_get_user_data(e);
	if (!fonts_set_text_size(size)) {
		return;
	}
	config_set_int("ui", "text_size", size);
	config_save();
	refresh_text_size_pills();
}

// ---------------------------------------------------------------------------
// Settings -> Appearance -> Font
//
// The face the whole interface is drawn with, as a row of pills: the families
// in this firmware first (MiSans, and the others its fonts directory carries),
// then whatever the user has put in the Fonts folder on the card. See fonts.c
// for what a choice means and what it costs.
//
// The pills are the family's own names, so they are not translated, and the
// row is built from what is actually there: a family whose files are missing
// is not offered, and a card font appears when the card does -- which is why
// the row is looked at again every time the page is opened.
// ---------------------------------------------------------------------------

// The families in the firmware plus the ones on the card, as fonts_choices()
// reports them: a handful, and the row wraps onto as many lines as it needs
// if there are ever more -- the page scrolls, the row does not.
#define FONT_CHOICES_MAX 36
#define FONT_ID_MAX 160

static lv_obj_t *font_section_pill[FONT_SECTION_COUNT];
static lv_obj_t *font_summary_label;
static font_section_t active_font_section = FONT_SECTION_UI;
static lv_obj_t *font_pills;
static lv_obj_t *font_pill[FONT_CHOICES_MAX];
static char font_pill_id[FONT_CHOICES_MAX][FONT_ID_MAX]; // the pill's own copy: fonts_choices() reuses its buffers
static int font_pill_count;

static const char *font_section_cfg_key(font_section_t sec) {
	switch (sec) {
	case FONT_SECTION_CLOCK:  return "clock_font";
	case FONT_SECTION_PLAYER: return "player_font";
	case FONT_SECTION_LYRICS: return "lyrics_font";
	default:                  return "font";
	}
}

static void refresh_font_summary(void) {
	if (!font_summary_label) return;
	char buf[384];
	snprintf(buf, sizeof(buf),
			 "%s: %s\n"
			 "%s: %s\n"
			 "%s: %s\n"
			 "%s: %s",
			 tr("appearance_font_section_ui"), fonts_label_for_id(fonts_section_choice(FONT_SECTION_UI)),
			 tr("appearance_font_section_clock"), fonts_label_for_id(fonts_section_choice(FONT_SECTION_CLOCK)),
			 tr("appearance_font_section_player"), fonts_label_for_id(fonts_section_choice(FONT_SECTION_PLAYER)),
			 tr("appearance_font_section_lyrics"), fonts_label_for_id(fonts_section_choice(FONT_SECTION_LYRICS)));
	lv_label_set_text(font_summary_label, buf);
}

// Paints the chosen section and family as filled accent pills, the rest quiet.
static void refresh_font_pills(void) {
	for (int s = 0; s < FONT_SECTION_COUNT; s++) {
		if (font_section_pill[s]) {
			settingsrow_pill_active(font_section_pill[s], s == (int)active_font_section);
		}
	}
	const char *active_id = fonts_section_choice(active_font_section);
	for (int i = 0; i < font_pill_count; i++) {
		settingsrow_pill_active(font_pill[i], strcmp(font_pill_id[i], active_id) == 0);
	}
	refresh_font_summary();
}

static void font_pick_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) {
		return;
	}
	int index = (int)(intptr_t)lv_event_get_user_data(e) - 1;
	if (index < 0 || index >= font_pill_count) {
		return;
	}
	const char *id = font_pill_id[index];
	if (!fonts_set_section_face(active_font_section, id)) {
		toast_error("appearance_font_failed");
		refresh_font_pills();
		return;
	}
	config_set("ui", font_section_cfg_key(active_font_section), id);
	config_save();
	refresh_font_pills();
}

static void font_pills_rebuild(void) {
	const char *raw_ids[FONT_CHOICES_MAX];
	const char *raw_labels[FONT_CHOICES_MAX];
	int raw_count = fonts_choices(raw_ids, raw_labels, FONT_CHOICES_MAX - 1);

	const char *ids[FONT_CHOICES_MAX];
	const char *labels[FONT_CHOICES_MAX];
	int count = 0;
	if (active_font_section != FONT_SECTION_UI) {
		ids[count] = FONT_INHERIT_ID;
		labels[count] = tr("appearance_font_inherit");
		count++;
	}
	for (int i = 0; i < raw_count && count < FONT_CHOICES_MAX; i++) {
		ids[count] = raw_ids[i];
		labels[count] = raw_labels[i];
		count++;
	}

	bool same = count == font_pill_count;
	for (int i = 0; same && i < count; i++) {
		same = strcmp(ids[i], font_pill_id[i]) == 0;
	}
	if (same) {
		refresh_font_pills();
		return;
	}

	lv_obj_clean(font_pills);
	font_pill_count = count;
	for (int i = 0; i < count; i++) {
		snprintf(font_pill_id[i], FONT_ID_MAX, "%s", ids[i]);
		font_pill[i] = settingsrow_pill_text(font_pills, labels[i], i + 1, font_pick_cb);
	}
	refresh_font_pills();
}

static void font_section_pick_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) {
		return;
	}
	int sec = (int)(intptr_t)lv_event_get_user_data(e);
	if (sec < 0 || sec >= FONT_SECTION_COUNT) {
		return;
	}
	active_font_section = (font_section_t)sec;
	font_pills_rebuild();
}

static void font_pills_reload_cb(lv_event_t *e) {
	(void)e;
	font_pills_rebuild();
}

static void font_rescan_sd_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	if (!gui_card_available()) {
		toast_error("download_no_card");
		return;
	}
	int found = fonts_rescan_card();
	font_pills_rebuild();
	if (found > 0) {
		char msg[128];
		snprintf(msg, sizeof(msg), tr("appearance_font_rescanned"), found);
		toast_plain(msg);
	} else {
		toast_plain("appearance_font_none_found");
	}
}

// Paints the active theme choice. Dark and Light keep their original filled
// accent treatment; the blue-, amber- and true-black palettes use the quieter
// outlined selected pill that suits their compact V1 appearance card.
static void refresh_buttons(void) {
	theme_kind_t active_kind = theme_get_kind();
	for (int i = 0; i <= THEME_KIND_CUSTOM; i++) {
		lv_obj_t *button = theme_buttons[i];
		if (!button) {
			continue;
		}
		lv_obj_t *label = lv_obj_get_child(button, 0);
		bool active = i == (int)active_kind;
		bool outlined = theme_uses_function_glyphs();
		if (active && outlined) {
			// OLED's outlined pill stays black inside: a quarter of its white
			// accent would be a grey fill.
			lv_color_t fill = theme_is_oled() ? theme()->surface : lv_color_mix(theme()->accent, theme()->surface, (lv_opa_t)64);
			lv_obj_set_style_bg_color(button, fill, 0);
			lv_obj_set_style_text_color(label, theme()->text_primary, 0);
			lv_obj_set_style_border_width(button, 1, 0);
			lv_obj_set_style_border_color(button, theme()->accent, 0);
			lv_obj_set_style_border_opa(button, LV_OPA_COVER, 0);
		} else if (active) {
			lv_obj_set_style_bg_color(button, theme()->accent, 0);
			lv_obj_set_style_text_color(label, theme_on_accent(), 0);
			lv_obj_set_style_border_width(button, 0, 0);
		} else {
			lv_obj_set_style_bg_color(button, theme()->surface_pressed, 0);
			lv_obj_set_style_text_color(label, theme()->text_primary, 0);
			lv_obj_set_style_border_width(button, 0, 0);
		}
		// Liquid Glass draws its pills as glass too: the chosen one the accent
		// as a tinted pane, the rest the dark panel ground, both semi-transparent
		// with light ink -- the same treatment the Settings and Gearboy pills
		// wear. The outlined branch above mixes the accent toward the surface,
		// which is white in glass, so it left a near-white slab with a bright
		// accent border; use the accent itself and drop that border here.
		if (theme_is_liquid_glass()) {
			lv_obj_set_style_bg_color(button, active ? theme()->accent : theme()->panel, 0);
			lv_obj_set_style_bg_opa(button, active ? THEME_GLASS_ACCENT_OPA : THEME_GLASS_PANEL_OPA, 0);
			lv_obj_set_style_text_color(label, active ? theme_on_accent() : theme()->text_primary, 0);
			lv_obj_set_style_border_width(button, 0, 0);
		} else {
			lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
		}
	}
}

// The active circle wears a ring in the text colour; the rest sit flat. A
// light circle under light text (OLED's white) takes a black ring instead,
// with a hairline of the text colour around it, or the ring would vanish.
static void refresh_accent_buttons(void) {
	int active_accent = theme_get_accent();
	for (int i = 0; i < THEME_ACCENT_COUNT; i++) {
		if (!btn_accent[i]) {
			continue;
		}
		lv_color_t fill = theme_accent_preset(i);
		lv_obj_set_style_bg_color(btn_accent[i], fill, 0);
		bool light_on_light = theme_color_is_light(fill) && theme_color_is_light(theme()->text_primary);
		if (i == active_accent) {
			lv_obj_set_style_border_width(btn_accent[i], 3, 0);
			lv_obj_set_style_border_color(btn_accent[i], light_on_light ? lv_color_black() : theme()->text_primary, 0);
			lv_obj_set_style_border_opa(btn_accent[i], LV_OPA_COVER, 0);
		} else {
			lv_obj_set_style_border_width(btn_accent[i], 0, 0);
		}
		if (i == active_accent && light_on_light) {
			lv_obj_set_style_outline_width(btn_accent[i], 2, 0);
			lv_obj_set_style_outline_pad(btn_accent[i], 0, 0);
			lv_obj_set_style_outline_color(btn_accent[i], theme()->text_primary, 0);
			lv_obj_set_style_outline_opa(btn_accent[i], LV_OPA_COVER, 0);
		} else {
			lv_obj_set_style_outline_width(btn_accent[i], 0, 0);
		}
	}
	if (btn_custom_accent && custom_accent_swatch && custom_accent_hex) {
		bool is_custom = theme_has_custom_accent();
		lv_color_t c = is_custom ? theme_get_custom_accent() : theme()->accent;
		lv_obj_set_style_bg_color(custom_accent_swatch, c, 0);
		char hex[16];
		snprintf(hex, sizeof(hex), "#%02X%02X%02X", c.red, c.green, c.blue);
		lv_label_set_text(custom_accent_hex, hex);
		if (theme_is_liquid_glass()) {
			// The row blends into the Accent colour card like the colour circles:
			// no selection box and no glass rim (the shared card style would
			// otherwise outline it), resting or pressed. The swatch and the hex
			// value still name the chosen colour.
			lv_obj_set_style_border_width(btn_custom_accent, 0, 0);
			lv_obj_set_style_outline_width(btn_custom_accent, 0, 0);
			lv_obj_set_style_outline_width(btn_custom_accent, 0, LV_STATE_PRESSED);
		} else if (is_custom) {
			lv_obj_set_style_border_width(btn_custom_accent, 2, 0);
			lv_obj_set_style_border_color(btn_custom_accent, theme()->text_primary, 0);
			lv_obj_set_style_border_opa(btn_custom_accent, LV_OPA_COVER, 0);
		} else {
			lv_obj_set_style_border_width(btn_custom_accent, 0, 0);
		}
	}
}

static lv_color_t picker_hsv_to_rgb(uint16_t h, uint8_t s, uint8_t v) {
	float hf = (float)(h % 360) / 60.0f;
	float sf = (float)s / 100.0f;
	float vf = (float)v / 100.0f;
	int i = (int)hf;
	float f = hf - (float)i;
	float p = vf * (1.0f - sf);
	float q = vf * (1.0f - sf * f);
	float t = vf * (1.0f - sf * (1.0f - f));
	float r = 0, g = 0, b = 0;
	switch (i) {
	case 0: r = vf; g = t; b = p; break;
	case 1: r = q; g = vf; b = p; break;
	case 2: r = p; g = vf; b = t; break;
	case 3: r = p; g = q; b = vf; break;
	case 4: r = t; g = p; b = vf; break;
	default: r = vf; g = p; b = q; break;
	}
	return lv_color_make((uint8_t)(r * 255.0f + 0.5f),
						 (uint8_t)(g * 255.0f + 0.5f),
						 (uint8_t)(b * 255.0f + 0.5f));
}

static void picker_rgb_to_hsv(lv_color_t c, uint16_t *h_out, uint8_t *s_out, uint8_t *v_out) {
	float r = (float)c.red / 255.0f;
	float g = (float)c.green / 255.0f;
	float b = (float)c.blue / 255.0f;
	float max = r > g ? (r > b ? r : b) : (g > b ? g : b);
	float min = r < g ? (r < b ? r : b) : (g < b ? g : b);
	float d = max - min;
	float h = 0.0f;
	if (d > 0.0001f) {
		if (max == r) {
			h = 60.0f * ((g - b) / d + (g < b ? 6.0f : 0.0f));
		} else if (max == g) {
			h = 60.0f * ((b - r) / d + 2.0f);
		} else {
			h = 60.0f * ((r - g) / d + 4.0f);
		}
	}
	float s = max > 0.0001f ? (d / max) : 0.0f;
	*h_out = (uint16_t)(h + 0.5f) % 360;
	*s_out = (uint8_t)(s * 100.0f + 0.5f);
	*v_out = (uint8_t)(max * 100.0f + 0.5f);
}

#define PICKER_SV_W 248
#define PICKER_SV_H 148
#define PICKER_HUE_W 248
#define PICKER_HUE_H 26

static uint16_t picker_sv_buf[PICKER_SV_W * PICKER_SV_H];
static uint16_t picker_hue_buf[PICKER_HUE_W * PICKER_HUE_H];
static lv_image_dsc_t picker_sv_dsc;
static lv_image_dsc_t picker_hue_dsc;
static bool picker_hue_ready;

typedef struct {
	lv_obj_t *backdrop;
	lv_obj_t *preview;
	lv_obj_t *hex_label;
	lv_obj_t *sv_img;
	lv_obj_t *sv_cursor;
	lv_obj_t *hue_img;
	lv_obj_t *hue_thumb;
	uint16_t h;
	uint8_t s;
	uint8_t v;
	lv_color_t current;
} color_picker_ctx_t;

static color_picker_ctx_t picker_ctx;

static uint16_t picker_rgb565(lv_color_t c) {
	return (uint16_t)(((c.red & 0xF8) << 8) | ((c.green & 0xFC) << 3) | (c.blue >> 3));
}

static void picker_render_hue(void) {
	if (picker_hue_ready) {
		return;
	}
	picker_hue_ready = true;
	for (int x = 0; x < PICKER_HUE_W; x++) {
		uint16_t h = (uint16_t)((x * 359) / (PICKER_HUE_W - 1));
		uint16_t px = picker_rgb565(picker_hsv_to_rgb(h, 100, 100));
		for (int y = 0; y < PICKER_HUE_H; y++) {
			picker_hue_buf[y * PICKER_HUE_W + x] = px;
		}
	}
	memset(&picker_hue_dsc, 0, sizeof(picker_hue_dsc));
	picker_hue_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
	picker_hue_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
	picker_hue_dsc.header.w = PICKER_HUE_W;
	picker_hue_dsc.header.h = PICKER_HUE_H;
	picker_hue_dsc.header.stride = PICKER_HUE_W * 2;
	picker_hue_dsc.data_size = sizeof(picker_hue_buf);
	picker_hue_dsc.data = (const uint8_t *)picker_hue_buf;
}

static void picker_render_sv(uint16_t hue) {
	for (int y = 0; y < PICKER_SV_H; y++) {
		uint8_t v = (uint8_t)(100 - (y * 100) / (PICKER_SV_H - 1));
		uint16_t *row = &picker_sv_buf[y * PICKER_SV_W];
		for (int x = 0; x < PICKER_SV_W; x++) {
			uint8_t s = (uint8_t)((x * 100) / (PICKER_SV_W - 1));
			row[x] = picker_rgb565(picker_hsv_to_rgb(hue, s, v));
		}
	}
	memset(&picker_sv_dsc, 0, sizeof(picker_sv_dsc));
	picker_sv_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
	picker_sv_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
	picker_sv_dsc.header.w = PICKER_SV_W;
	picker_sv_dsc.header.h = PICKER_SV_H;
	picker_sv_dsc.header.stride = PICKER_SV_W * 2;
	picker_sv_dsc.data_size = sizeof(picker_sv_buf);
	picker_sv_dsc.data = (const uint8_t *)picker_sv_buf;
	if (picker_ctx.sv_img) {
		lv_obj_invalidate(picker_ctx.sv_img);
	}
}

static void picker_update_preview(void) {
	picker_ctx.current = picker_hsv_to_rgb(picker_ctx.h, picker_ctx.s, picker_ctx.v);
	if (picker_ctx.preview) {
		lv_obj_set_style_bg_color(picker_ctx.preview, picker_ctx.current, 0);
	}
	if (picker_ctx.hex_label) {
		char buf[16];
		snprintf(buf, sizeof(buf), "#%02X%02X%02X",
				 picker_ctx.current.red, picker_ctx.current.green, picker_ctx.current.blue);
		lv_label_set_text(picker_ctx.hex_label, buf);
	}
	if (picker_ctx.sv_cursor) {
		int cx = (picker_ctx.s * (PICKER_SV_W - 1)) / 100 - 7;
		int cy = ((100 - picker_ctx.v) * (PICKER_SV_H - 1)) / 100 - 7;
		lv_obj_set_pos(picker_ctx.sv_cursor, cx, cy);
	}
	if (picker_ctx.hue_thumb) {
		int hx = (picker_ctx.h * (PICKER_HUE_W - 1)) / 359 - 4;
		lv_obj_set_pos(picker_ctx.hue_thumb, hx, 0);
	}
}

static void picker_sv_touch_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	if (code != LV_EVENT_PRESSED && code != LV_EVENT_PRESSING) {
		return;
	}
	lv_indev_t *indev = lv_indev_active();
	if (!indev || !picker_ctx.sv_img) {
		return;
	}
	lv_point_t pt;
	lv_indev_get_point(indev, &pt);
	lv_area_t area;
	lv_obj_get_coords(picker_ctx.sv_img, &area);
	int x = pt.x - area.x1;
	int y = pt.y - area.y1;
	if (x < 0) x = 0;
	if (x >= PICKER_SV_W) x = PICKER_SV_W - 1;
	if (y < 0) y = 0;
	if (y >= PICKER_SV_H) y = PICKER_SV_H - 1;
	picker_ctx.s = (uint8_t)((x * 100) / (PICKER_SV_W - 1));
	int v = 100 - (y * 100) / (PICKER_SV_H - 1);
	if (v < 8) v = 8;
	picker_ctx.v = (uint8_t)v;
	picker_update_preview();
}

static void picker_hue_touch_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	if (code != LV_EVENT_PRESSED && code != LV_EVENT_PRESSING) {
		return;
	}
	lv_indev_t *indev = lv_indev_active();
	if (!indev || !picker_ctx.hue_img) {
		return;
	}
	lv_point_t pt;
	lv_indev_get_point(indev, &pt);
	lv_area_t area;
	lv_obj_get_coords(picker_ctx.hue_img, &area);
	int x = pt.x - area.x1;
	if (x < 0) x = 0;
	if (x >= PICKER_HUE_W) x = PICKER_HUE_W - 1;
	picker_ctx.h = (uint16_t)((x * 359) / (PICKER_HUE_W - 1));
	picker_render_sv(picker_ctx.h);
	picker_update_preview();
}

static void picker_cancel_cb(lv_event_t *e) {
	(void)e;
	if (picker_ctx.backdrop) {
		lv_obj_del(picker_ctx.backdrop);
		memset(&picker_ctx, 0, sizeof(picker_ctx));
	}
}

static void picker_apply_cb(lv_event_t *e) {
	(void)e;
	lv_color_t chosen = picker_ctx.current;
	if (picker_ctx.backdrop) {
		lv_obj_del(picker_ctx.backdrop);
		memset(&picker_ctx, 0, sizeof(picker_ctx));
	}
	theme_set_custom_accent(chosen);
	refresh_accent_buttons();
}

static void open_color_picker_cb(lv_event_t *e) {
	(void)e;
	if (picker_ctx.backdrop) {
		return;
	}
	bool compact = appearance_compact;
	lv_color_t init = theme_has_custom_accent() ? theme_get_custom_accent() : theme()->accent;
	memset(&picker_ctx, 0, sizeof(picker_ctx));
	picker_rgb_to_hsv(init, &picker_ctx.h, &picker_ctx.s, &picker_ctx.v);
	if (picker_ctx.v < 10) {
		picker_ctx.v = 10;
	}

	picker_render_hue();
	picker_render_sv(picker_ctx.h);

	lv_obj_t *backdrop = lv_obj_create(lv_layer_top());
	lv_obj_set_size(backdrop, lv_pct(100), lv_pct(100));
	lv_obj_set_style_bg_color(backdrop, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(backdrop, theme_is_liquid_glass() ? LV_OPA_80 : LV_OPA_70, 0);
	lv_obj_set_style_border_width(backdrop, 0, 0);
	lv_obj_set_style_radius(backdrop, 0, 0);
	lv_obj_set_style_pad_all(backdrop, 0, 0);
	lv_obj_set_scrollable(backdrop, false);
	lv_obj_set_clickable(backdrop, true);
	picker_ctx.backdrop = backdrop;

	lv_obj_t *card = lv_obj_create(backdrop);
	lv_obj_set_width(card, PICKER_SV_W + 24);
	lv_obj_set_height(card, LV_SIZE_CONTENT);
	lv_obj_center(card);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, compact ? 12 : 16, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	if (theme_is_liquid_glass()) {
		lv_obj_set_style_bg_color(card, lv_color_make(18, 22, 34), 0);
		lv_obj_set_style_bg_opa(card, LV_OPA_90, 0);
		lv_obj_set_style_border_width(card, 1, 0);
		lv_obj_set_style_border_color(card, lv_color_white(), 0);
		lv_obj_set_style_border_opa(card, LV_OPA_30, 0);
	}
	lv_obj_set_style_shadow_width(card, 24, 0);
	lv_obj_set_style_pad_all(card, 12, 0);
	lv_obj_set_style_pad_gap(card, 10, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *hdr = lv_obj_create(card);
	lv_obj_set_size(hdr, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(hdr, 0, 0);
	lv_obj_set_style_border_width(hdr, 0, 0);
	lv_obj_set_style_pad_all(hdr, 0, 0);
	lv_obj_set_style_pad_gap(hdr, 8, 0);
	lv_obj_set_scrollable(hdr, false);
	lv_obj_set_flex_flow(hdr, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(hdr, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *swatch = lv_obj_create(hdr);
	lv_obj_set_size(swatch, 30, 30);
	lv_obj_set_style_radius(swatch, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_border_width(swatch, 1, 0);
	lv_obj_set_style_border_color(swatch, theme()->text_secondary, 0);
	lv_obj_set_style_bg_opa(swatch, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(swatch, false);
	picker_ctx.preview = swatch;

	lv_obj_t *title = lv_label_create(hdr);
	lv_label_set_text(title, tr("appearance_accent_colour"));
	lv_obj_add_style(title, &theme_style_text, 0);
	lv_obj_set_style_text_font(title, compact ? &font_ui_16 : &font_ui_20, 0);
	lv_obj_set_flex_grow(title, 1);

	lv_obj_t *hex_lbl = lv_label_create(hdr);
	lv_obj_add_style(hex_lbl, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(hex_lbl, &font_ui_14, 0);
	picker_ctx.hex_label = hex_lbl;

	// Interactive 2D Saturation x Value gradient canvas
	lv_obj_t *sv_wrap = lv_obj_create(card);
	lv_obj_remove_style_all(sv_wrap);
	lv_obj_set_size(sv_wrap, PICKER_SV_W, PICKER_SV_H);
	lv_obj_set_style_radius(sv_wrap, 8, 0);
	lv_obj_set_style_clip_corner(sv_wrap, true, 0);
	lv_obj_set_style_border_width(sv_wrap, 1, 0);
	lv_obj_set_style_border_color(sv_wrap, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(sv_wrap, LV_OPA_40, 0);
	lv_obj_set_scrollable(sv_wrap, false);

	lv_obj_t *sv_img = lv_image_create(sv_wrap);
	lv_image_set_src(sv_img, &picker_sv_dsc);
	lv_obj_set_size(sv_img, PICKER_SV_W, PICKER_SV_H);
	lv_obj_set_pos(sv_img, 0, 0);
	lv_obj_set_clickable(sv_img, true);
	lv_obj_add_event_cb(sv_img, picker_sv_touch_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(sv_img, picker_sv_touch_cb, LV_EVENT_PRESSING, NULL);
	picker_ctx.sv_img = sv_img;

	lv_obj_t *cursor = lv_obj_create(sv_wrap);
	lv_obj_remove_style_all(cursor);
	lv_obj_set_size(cursor, 14, 14);
	lv_obj_set_style_radius(cursor, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_opa(cursor, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(cursor, 2, 0);
	lv_obj_set_style_border_color(cursor, lv_color_white(), 0);
	lv_obj_set_style_outline_width(cursor, 1, 0);
	lv_obj_set_style_outline_color(cursor, lv_color_black(), 0);
	lv_obj_set_clickable(cursor, false);
	picker_ctx.sv_cursor = cursor;

	// Interactive rainbow Hue bar
	lv_obj_t *hue_wrap = lv_obj_create(card);
	lv_obj_remove_style_all(hue_wrap);
	lv_obj_set_size(hue_wrap, PICKER_HUE_W, PICKER_HUE_H);
	lv_obj_set_style_radius(hue_wrap, 6, 0);
	lv_obj_set_style_clip_corner(hue_wrap, true, 0);
	lv_obj_set_style_border_width(hue_wrap, 1, 0);
	lv_obj_set_style_border_color(hue_wrap, theme()->text_secondary, 0);
	lv_obj_set_style_border_opa(hue_wrap, LV_OPA_40, 0);
	lv_obj_set_scrollable(hue_wrap, false);

	lv_obj_t *hue_img = lv_image_create(hue_wrap);
	lv_image_set_src(hue_img, &picker_hue_dsc);
	lv_obj_set_size(hue_img, PICKER_HUE_W, PICKER_HUE_H);
	lv_obj_set_pos(hue_img, 0, 0);
	lv_obj_set_clickable(hue_img, true);
	lv_obj_add_event_cb(hue_img, picker_hue_touch_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(hue_img, picker_hue_touch_cb, LV_EVENT_PRESSING, NULL);
	picker_ctx.hue_img = hue_img;

	lv_obj_t *hue_thumb = lv_obj_create(hue_wrap);
	lv_obj_remove_style_all(hue_thumb);
	lv_obj_set_size(hue_thumb, 8, PICKER_HUE_H);
	lv_obj_set_style_radius(hue_thumb, 3, 0);
	lv_obj_set_style_bg_opa(hue_thumb, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(hue_thumb, 2, 0);
	lv_obj_set_style_border_color(hue_thumb, lv_color_white(), 0);
	lv_obj_set_style_outline_width(hue_thumb, 1, 0);
	lv_obj_set_style_outline_color(hue_thumb, lv_color_black(), 0);
	lv_obj_set_clickable(hue_thumb, false);
	picker_ctx.hue_thumb = hue_thumb;

	lv_obj_t *btns = lv_obj_create(card);
	lv_obj_set_size(btns, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(btns, 0, 0);
	lv_obj_set_style_border_width(btns, 0, 0);
	lv_obj_set_style_pad_all(btns, 0, 0);
	lv_obj_set_style_pad_gap(btns, 8, 0);
	lv_obj_set_scrollable(btns, false);
	lv_obj_set_flex_flow(btns, LV_FLEX_FLOW_ROW);

	lv_obj_t *cancel_btn = lv_btn_create(btns);
	lv_obj_set_flex_grow(cancel_btn, 1);
	lv_obj_set_height(cancel_btn, 36);
	lv_obj_set_style_radius(cancel_btn, 8, 0);
	if (theme_is_liquid_glass()) {
		lv_obj_set_style_bg_color(cancel_btn, lv_color_make(48, 54, 72), 0);
		lv_obj_set_style_bg_opa(cancel_btn, LV_OPA_COVER, 0);
		lv_obj_set_style_border_width(cancel_btn, 1, 0);
		lv_obj_set_style_border_color(cancel_btn, lv_color_white(), 0);
		lv_obj_set_style_border_opa(cancel_btn, LV_OPA_30, 0);
	} else {
		lv_obj_set_style_bg_color(cancel_btn, theme()->surface_pressed, 0);
		lv_obj_set_style_bg_opa(cancel_btn, LV_OPA_COVER, 0);
	}
	lv_obj_set_style_shadow_width(cancel_btn, 0, 0);
	lv_obj_add_event_cb(cancel_btn, picker_cancel_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *cancel_lbl = lv_label_create(cancel_btn);
	lv_label_set_text(cancel_lbl, tr("cancel"));
	lv_obj_add_style(cancel_lbl, &theme_style_text, 0);
	lv_obj_set_style_text_font(cancel_lbl, &font_ui_16, 0);
	lv_obj_center(cancel_lbl);

	lv_obj_t *apply_btn = lv_btn_create(btns);
	lv_obj_set_flex_grow(apply_btn, 1);
	lv_obj_set_height(apply_btn, 36);
	lv_obj_set_style_radius(apply_btn, 8, 0);
	lv_obj_add_style(apply_btn, &theme_style_accent_bg, 0);
	lv_obj_set_style_shadow_width(apply_btn, 0, 0);
	lv_obj_add_event_cb(apply_btn, picker_apply_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *apply_lbl = lv_label_create(apply_btn);
	lv_label_set_text(apply_lbl, tr("apply"));
	lv_obj_set_style_text_font(apply_lbl, &font_ui_16, 0);
	lv_obj_center(apply_lbl);

	picker_update_preview();
}

static void accent_pick_cb(lv_event_t *e) {
	int index = (int)(intptr_t)lv_event_get_user_data(e);
	theme_set_accent(index);
	refresh_accent_buttons();
}

static lv_obj_t *make_accent_circle(lv_obj_t *parent, int index, bool compact) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_size(btn, compact ? 28 : 44, compact ? 28 : 44);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_bg_color(btn, theme_accent_preset(index), 0);
	lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
	lv_obj_add_event_cb(btn, accent_pick_cb, LV_EVENT_CLICKED, (void *)(intptr_t)index);
	return btn;
}

// Paints the clock-position pills the same way: accent on the active one.
static void refresh_clock_buttons(void) {
	int active = (int)config_get_int("screen", "clock_pos", TOPBAR_CLOCK_CENTER);
	for (int i = 0; i < 4; i++) {
		if (!btn_clock[i]) {
			continue;
		}
		// Same pill treatment as every other choice row: dark glass under
		// Liquid Glass (never a solid white blob), accent on the active one.
		settingsrow_pill_active(btn_clock[i], i == active);
	}
}

static void clock_pos_cb(lv_event_t *e) {
	int pos = (int)(intptr_t)lv_event_get_user_data(e);
	config_set_int("screen", "clock_pos", pos);
	config_save();
	topbar_set_clock_position(pos);
	refresh_clock_buttons();
}

static lv_obj_t *make_clock_choice(lv_obj_t *parent, const char *text, int pos, bool compact) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_size(btn, LV_SIZE_CONTENT, compact ? 36 : 64);
	lv_obj_set_style_pad_hor(btn, compact ? 8 : 14, 0);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0); // Adwaita pill button
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_add_event_cb(btn, clock_pos_cb, LV_EVENT_CLICKED, (void *)(intptr_t)pos);

	lv_obj_t *label = lv_label_create(btn);
	lv_label_set_text(label, tr(text));
	lv_obj_set_style_text_font(label, compact ? &font_ui_16 : &font_ui_24, 0);
	lv_obj_center(label);

	return btn;
}

static void theme_pick_cb(lv_event_t *e) {
	theme_kind_t kind = (theme_kind_t)(intptr_t)lv_event_get_user_data(e);
	if (kind == THEME_KIND_CUSTOM && !theme_reload_custom()) {
		toast_error("appearance_custom_invalid");
		return;
	}
	theme_set_kind(kind);
	refresh_buttons();
	appearance_preview_refresh();
}

// The two card-content rows name what is currently in force: the Themes file
// Custom wears, and the icon set the interface draws with. Both change on the
// pages those rows open, so both are re-read every time Appearance comes up.
static void refresh_custom_theme_value(void) {
	if (!custom_theme_value) {
		return;
	}
	char label[64];
	theme_item_label(theme_custom_file(), label, sizeof(label));
	lv_label_set_text(custom_theme_value, label);
}

static void refresh_iconset_value(void) {
	if (!iconset_value) {
		return;
	}
	const char *name = iconset_active_name();
	char label[64];
	if (strcmp(name, ICONSET_BUILTIN_MINIMAL) == 0) {
		snprintf(label, sizeof(label), "%s", tr("appearance_icon_set_minimal"));
	} else if (name[0]) {
		theme_item_label(name, label, sizeof(label));
	} else {
		snprintf(label, sizeof(label), "%s", tr("appearance_icon_set_default"));
	}
	lv_label_set_text(iconset_value, label);
}

// The switch that lets a selected custom palette wear the Tokyo-style
// function-matched layout instead of the classic artwork. Saved first, then
// repainted: the gate feeds the menu, grid and topbar rebuilds through the
// theme refresh, so the reflow lands in the same event.
static void custom_tokyo_cb(lv_event_t *e) {
	(void)e;
	// The stored switch rather than the event target, matching the other
	// toggles in the settings pages.
	bool on = lv_obj_has_state(custom_tokyo_switch, LV_STATE_CHECKED);
	theme_set_custom_tokyo_layout(on);
	theme_repaint();
	refresh_buttons();
	appearance_preview_refresh();
}

// Reflow all registered pages immediately, without changing the palette.
static void original_layout_cb(lv_event_t *e) {
	(void)e;
	theme_set_original_layout(lv_obj_has_state(original_layout_switch, LV_STATE_CHECKED));
	theme_repaint();
	refresh_buttons();
	appearance_preview_refresh();
}

#define BOOT_LIGHT_COUNT ((BOOTLOGO_LIGHT_MAX - BOOTLOGO_LIGHT_MIN) / BOOTLOGO_LIGHT_STEP + 1)

// ---------------------------------------------------------------------------
// The boot screen: the picture the next power-on opens with
//
// Five choices -- Stock, Retrospace, Space, Travelling in space and Custom --
// painted like the theme pair above. The first four are pictures the firmware
// carries; Custom is a picture of the user's own from the Bootlogo folder on
// the card, made into the boot screen by the page this row opens (see
// bootpicpage.h).
//
// The choice is the one setting on this page that is not only a config value:
// it also goes into the flash marker the boot script reads, because that
// script runs before any filesystem a config could live on is mounted. What
// is picked here is therefore what the next boot shows, and nothing before
// it.
// ---------------------------------------------------------------------------

static void refresh_boot_buttons(void) {
	int choice = theme_boot_screen();
	for (int i = 0; i < 5; i++) {
		if (!btn_boot[i]) {
			continue;
		}
		// Same pill treatment as every other choice row: dark glass under
		// Liquid Glass (a white frost would hide the white label), accent on
		// the active one.
		settingsrow_pill_active(btn_boot[i], i == choice);
	}
}

// The row's value: which file in the card's Bootlogo folder the custom
// picture was last made from, or "None". Read again on every visit, because
// the picker changes it on a page of its own.
//
// The name is only shown while the copy is still there. Without it the boot
// screen is one of the four built-in pictures however the row reads, and a
// row naming a picture that no longer boots is worse than one saying None.
static void refresh_boot_picture(void) {
	if (!boot_picture_value) {
		return;
	}
	const char *name = bootpic_present() ? theme_boot_screen_custom() : "";
	lv_label_set_text(boot_picture_value, name[0] ? name : tr("appearance_boot_picture_none"));
}

static void boot_pick_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) {
		return;
	}
	int choice = (int)(intptr_t)lv_event_get_user_data(e);

	// Custom with nothing behind it is not a choice that can be made here;
	// it is a request to go and pick a picture. theme_set_boot_screen()
	// would refuse it too -- see the reason there.
	if (choice == BOOTLOGO_CUSTOM && !bootpic_present()) {
		switch_screen(bootpicpage_screen);
		return;
	}

	theme_set_boot_screen(choice);
	refresh_boot_buttons();
}

// The card's fonts are not the only thing that can change under this page:
// the picture the boot screen was made from can be changed, or its card taken
// out, while the picker is open. Both are read again on the way in.
static void custom_card_refresh_cb(lv_event_t *e) {
	(void)e;
	// The player may have started without a card and mounted one later.
	theme_set_card_root(storage_sd_root());
	theme_reload_custom();
}

// The two rows that name card content re-read what is in force, which the
// pages they open may have changed: a set swapped, a different file picked.
static void card_rows_refresh_cb(lv_event_t *e) {
	(void)e;
	refresh_custom_theme_value();
	refresh_iconset_value();
	// Re-set the background name now the row has its width, so a long file
	// name ellipsizes into the value column instead of running over the name.
	glass_bg_show();
}

static void boot_light_show(void);

static void boot_card_refresh_cb(lv_event_t *e) {
	(void)e;
	refresh_boot_picture();
	refresh_boot_buttons();
	boot_light_show();
}

// The splash is drawn before the config is mounted, so this slider writes the
// same flash marker as the picture choice: the next boot is the first one it
// affects. 60% is the stock level and is what a player keeps on update.
static void boot_light_show(void) {
	if (boot_light_value) {
		lv_label_set_text_fmt(boot_light_value, "%d%%", theme_boot_brightness());
	}
	if (boot_light_slider) {
		lv_slider_set_value(boot_light_slider,
							(theme_boot_brightness() - BOOTLOGO_LIGHT_MIN) / BOOTLOGO_LIGHT_STEP, LV_ANIM_OFF);
	}
}

// The label follows the finger; the flash marker waits for the finger to lift.
// A slider fires VALUE_CHANGED many times in one drag and NAND has a finite
// number of erase cycles.
static void boot_light_changed_cb(lv_event_t *e) {
	(void)e;
	int light = BOOTLOGO_LIGHT_MIN + (int)lv_slider_get_value(boot_light_slider) * BOOTLOGO_LIGHT_STEP;
	lv_label_set_text_fmt(boot_light_value, "%d%%", light);
}

static void boot_light_released_cb(lv_event_t *e) {
	(void)e;
	int light = BOOTLOGO_LIGHT_MIN + (int)lv_slider_get_value(boot_light_slider) * BOOTLOGO_LIGHT_STEP;
	theme_set_boot_brightness(light);
	boot_light_show();
}

// ---------------------------------------------------------------------------
// The Liquid Glass background: which picture from the card, and how dark it
// sits behind the glass. Both rows exist only under Liquid Glass; every other
// theme is opaque and has no wallpaper to choose or dim.
// ---------------------------------------------------------------------------

#define GLASS_DIM_STEP 5
#define GLASS_DIM_COUNT (GLASSBG_DIM_MAX / GLASS_DIM_STEP + 1)

static void glass_bg_show(void) {
	if (!glass_bg_value) {
		return;
	}
	const char *name = glassbg_current_name();
	scrolltext_set(glass_bg_value, name[0] ? name : tr("glassbg_default"));
	// A file name from the card can be long: keep it inside the value column
	// and let scrolltext scroll it smoothly when wider than the column.
	lv_obj_t *row = lv_obj_get_parent(glass_bg_value);
	int32_t w = lv_obj_get_content_width(row);
	if (w > 0) {
		const lv_font_t *f = lv_obj_get_style_text_font(glass_bg_value, LV_PART_MAIN);
		lv_obj_set_width(glass_bg_value, w * 55 / 100);
		if (f) {
			lv_obj_set_height(glass_bg_value, lv_font_get_line_height(f));
		}
		lv_obj_set_style_text_align(glass_bg_value, LV_TEXT_ALIGN_RIGHT, 0);
		lv_obj_align(glass_bg_value, LV_ALIGN_RIGHT_MID, 0, 0);
	}
	if (glass_crop_value) {
		int fit = GLASSBG_FIT_COVER, zoom = 100;
		glassbg_get_crop(&fit, &zoom, NULL, NULL);
		char buf[64];
		snprintf(buf, sizeof(buf), "%s \xC2\xB7 %d%%", tr(fit == GLASSBG_FIT_COVER ? "homescreen_fit_cover" : "homescreen_fit_contain"), zoom);
		lv_label_set_text(glass_crop_value, buf);
		lv_obj_t *crop_row = lv_obj_get_parent(glass_crop_value);
		int32_t cw = lv_obj_get_content_width(crop_row);
		if (cw > 0) {
			lv_label_set_long_mode(glass_crop_value, LV_LABEL_LONG_DOT);
			lv_obj_set_width(glass_crop_value, cw * 62 / 100);
			lv_obj_set_style_text_align(glass_crop_value, LV_TEXT_ALIGN_RIGHT, 0);
			lv_obj_align(glass_crop_value, LV_ALIGN_RIGHT_MID, 0, 0);
		}
	}
}

static void glass_crop_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) {
		return;
	}
	glassbgpage_open_crop(appearance_screen);
}

static void glass_dim_show(void) {
	if (glass_dim_value) {
		lv_label_set_text_fmt(glass_dim_value, "%d%%", glassbg_dim_percent());
	}
	if (glass_dim_slider) {
		lv_slider_set_value(glass_dim_slider, glassbg_dim_percent() / GLASS_DIM_STEP, LV_ANIM_OFF);
	}
}

// The label and the backdrop follow the finger; the flash write waits for it
// to lift -- the same bargain the boot brightness slider makes, since a drag
// fires VALUE_CHANGED many times and NAND has a finite number of erase cycles.
static void glass_dim_changed_cb(lv_event_t *e) {
	(void)e;
	int dim = (int)lv_slider_get_value(glass_dim_slider) * GLASS_DIM_STEP;
	lv_label_set_text_fmt(glass_dim_value, "%d%%", dim);
	glassbg_preview_dim(dim);
}

static void glass_dim_released_cb(lv_event_t *e) {
	(void)e;
	glassbg_set_dim((int)lv_slider_get_value(glass_dim_slider) * GLASS_DIM_STEP);
	glass_dim_show();
}

// Blurred artwork instead of the wallpaper: glassbg owns the choice and the
// fallback; the player builds the blur from the sleeve on hand and repaints.
static void glass_artwork_cb(lv_event_t *e) {
	(void)e;
	glassbg_set_artwork(lv_obj_has_state(glass_artwork_toggle, LV_STATE_CHECKED));
}

// The four names are not translated, the way a font's name is not: they are
// the names this setting gives the four pictures, and they are the words the
// flash notes and the changelog use. "Custom" is -- it is not a picture's
// name but what the fifth choice is.
static lv_obj_t *make_boot_choice(lv_obj_t *parent, const char *text, int choice, bool compact) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_size(btn, LV_SIZE_CONTENT, compact ? 40 : 64);
	lv_obj_set_style_pad_hor(btn, compact ? 14 : 34, 0);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0); // Adwaita pill button
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_add_event_cb(btn, boot_pick_cb, LV_EVENT_CLICKED, (void *)(intptr_t)choice);

	lv_obj_t *label = lv_label_create(btn);
	lv_label_set_text(label, text);
	lv_obj_set_style_text_font(label, compact ? &font_ui_18 : &font_ui_24, 0);
	lv_obj_center(label);

	return btn;
}

static lv_obj_t *make_theme_choice(lv_obj_t *parent, const char *text, theme_kind_t kind, bool compact) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_size(btn, compact ? lv_pct(48) : LV_SIZE_CONTENT, compact ? 34 : 64);
	lv_obj_set_style_pad_hor(btn, compact ? 5 : 34, 0);
	lv_obj_set_style_radius(btn, compact ? 7 : LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	// Two compact columns leave enough width for each full theme label and
	// avoid flex items painting over one another on the 240 px V1 panel.
	lv_obj_set_flex_grow(btn, 0);
	lv_obj_add_event_cb(btn, theme_pick_cb, LV_EVENT_CLICKED, (void *)(intptr_t)kind);

	lv_obj_t *label = lv_label_create(btn);
	lv_label_set_text(label, tr(text));
	lv_obj_set_style_text_font(label, compact ? &font_ui_14 : &font_ui_24, 0);
	lv_obj_center(label);

	return btn;
}

static lv_obj_t *theme_preview_card(lv_obj_t *parent, const char *title, bool compact) {
	lv_obj_t *card = lv_obj_create(parent);
	lv_obj_set_width(card, lv_pct(100));
	lv_obj_set_height(card, LV_SIZE_CONTENT);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, compact ? 10 : 12, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, compact ? 8 : 20, 0);
	lv_obj_set_style_pad_gap(card, compact ? 6 : 14, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_event_bubble(card, true);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

	lv_obj_t *name = lv_label_create(card);
	lv_label_set_text(name, tr(title));
	lv_obj_add_style(name, &theme_style_text, 0);
	lv_obj_set_style_text_font(name, compact ? &font_ui_16 : &font_ui_24, 0);
	return card;
}

static void appearance_preview_refresh(void) {
	bool tokyo = theme_is_tokyo_night();
	bool amber = theme_is_amber_on_black();
	bool oled = theme_is_oled();
	bool glass = theme_is_liquid_glass();
	bool colorful = theme_is_colorful();
	bool show = bp_is_tempotec_v1() && (tokyo || amber || oled || glass || colorful);
	if (theme_palette_card) {
		lv_obj_set_hidden(theme_palette_card, !show);
	}
	if (theme_palette_title) {
		const char *title = amber ? "appearance_amber_palette"
							: oled ? "appearance_oled_palette"
							: glass ? "appearance_glass_palette"
							: colorful ? "appearance_colorful_palette"
									: "appearance_tokyo_palette";
		lv_label_set_text(theme_palette_title, tr(title));
	}
	if (function_glyph_card) {
		lv_obj_set_hidden(function_glyph_card, !show || !theme_uses_function_glyphs());
	}

	// The background picture and its dim are Liquid Glass alone: the other
	// themes paint opaque pages with no wallpaper behind them.
	bool show_wp = glass || homescreen_enabled();
	if (glass_bg_card) {
		lv_obj_set_hidden(glass_bg_card, !show_wp);
	}
	if (glass_crop_card) {
		lv_obj_set_hidden(glass_crop_card, !show_wp);
	}
	if (glass_dim_card) {
		lv_obj_set_hidden(glass_dim_card, !glass);
	}
	if (glass_dim_note) {
		lv_obj_set_hidden(glass_dim_note, !glass);
	}
	if (glass_artwork_card) {
		lv_obj_set_hidden(glass_artwork_card, !glass);
	}
	if (glass_artwork_note) {
		lv_obj_set_hidden(glass_artwork_note, !glass);
	}
	if (borders_card) {
		lv_obj_set_hidden(borders_card, !glass);
	}
	if (borders_note) {
		lv_obj_set_hidden(borders_note, !glass);
	}
	glass_bg_show();
	glass_dim_show();

	// Tokyo Night keeps its semantic hues. Amber on Black shows the distinct
	// dark track, subdued star, playback, artist and cream-title colors from
	// the reference screen instead of looking like the Tokyo palette. OLED is
	// its ramp of greys, black to white, ending on the accent: the page and the
	// cards, both black, then the track under the progress bar.
	lv_color_t swatches[8];
	if (oled) {
		swatches[0] = theme()->screen_bg;
		swatches[1] = theme()->surface;
		swatches[2] = theme_player_chrome_color(THEME_PLAYER_CHROME_PROGRESS_REST);
		swatches[3] = theme_player_chrome_color(THEME_PLAYER_CHROME_SHUFFLE_IDLE);
		swatches[4] = theme_player_chrome_color(THEME_PLAYER_CHROME_MUTED);
		swatches[5] = theme_player_chrome_color(THEME_PLAYER_CHROME_SECONDARY);
		swatches[6] = theme_player_chrome_color(THEME_PLAYER_CHROME_PRIMARY);
		swatches[7] = theme()->accent;
	} else if (amber) {
		swatches[0] = theme()->screen_bg;
		swatches[1] = theme()->surface;
		swatches[2] = theme()->surface_pressed;
		swatches[3] = theme_player_chrome_color(THEME_PLAYER_CHROME_PROGRESS_REST);
		swatches[4] = theme_player_chrome_color(THEME_PLAYER_CHROME_MUTED);
		swatches[5] = theme_player_chrome_color(THEME_PLAYER_CHROME_PLAYBACK);
		swatches[6] = theme_player_chrome_color(THEME_PLAYER_CHROME_SECONDARY);
		swatches[7] = theme_player_chrome_color(THEME_PLAYER_CHROME_PRIMARY);
	} else {
		swatches[0] = theme()->screen_bg;
		swatches[1] = theme()->surface;
		swatches[2] = theme()->text_primary;
		swatches[3] = theme()->accent;
		swatches[4] = theme_semantic_color(THEME_SEMANTIC_CYAN);
		swatches[5] = theme_semantic_color(THEME_SEMANTIC_PURPLE);
		swatches[6] = theme_semantic_color(THEME_SEMANTIC_GREEN);
		swatches[7] = theme_semantic_color(THEME_SEMANTIC_RED);
	}
	for (int i = 0; i < 8; i++) {
		if (!theme_palette_swatches[i]) {
			continue;
		}
		lv_obj_set_style_bg_color(theme_palette_swatches[i], swatches[i], 0);
		if (amber || oled) {
			// The near-black swatches otherwise disappear into the card and
			// look like unpainted boxes on the low-contrast V1 panel.
			lv_obj_set_style_border_width(theme_palette_swatches[i], 1, 0);
			lv_obj_set_style_border_color(theme_palette_swatches[i], theme()->text_secondary, 0);
			lv_obj_set_style_border_opa(theme_palette_swatches[i], LV_OPA_50, 0);
		} else {
			lv_obj_set_style_border_width(theme_palette_swatches[i], 0, 0);
		}
	}

	static const theme_semantic_t tones[4] = {
		THEME_SEMANTIC_CYAN, THEME_SEMANTIC_BLUE, THEME_SEMANTIC_BLUE, THEME_SEMANTIC_PURPLE,
	};
	for (int i = 0; i < 4; i++) {
		if (!function_glyph_icons[i]) {
			continue;
		}
		lv_obj_set_style_image_recolor(function_glyph_icons[i], theme_semantic_color(tones[i]), 0);
		lv_obj_set_style_image_recolor_opa(function_glyph_icons[i], LV_OPA_COVER, 0);
	}
}

static void build_theme_previews(lv_obj_t *container, bool compact) {
	if (!compact) {
		return;
	}

	theme_palette_card = theme_preview_card(container, "appearance_tokyo_palette", compact);
	theme_palette_title = lv_obj_get_child(theme_palette_card, 0);
	lv_obj_t *palette = lv_obj_create(theme_palette_card);
	lv_obj_set_size(palette, lv_pct(100), 13);
	lv_obj_set_style_bg_opa(palette, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(palette, 0, 0);
	lv_obj_set_style_pad_all(palette, 0, 0);
	lv_obj_set_style_pad_column(palette, 3, 0);
	lv_obj_set_flex_flow(palette, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(palette, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	for (int i = 0; i < 8; i++) {
		lv_obj_t *swatch = lv_obj_create(palette);
		lv_obj_set_height(swatch, 12);
		lv_obj_set_flex_grow(swatch, 1);
		lv_obj_set_style_bg_opa(swatch, LV_OPA_COVER, 0);
		lv_obj_set_style_border_width(swatch, 0, 0);
		lv_obj_set_style_radius(swatch, 3, 0);
		// The default theme hands every plain object its card padding, which
		// is taller than this 12 px box, so LVGL counted each swatch as
		// scrollable and drew its tiny grey scrollbar pill inside the colour
		// chip -- the cool specks that showed up over the amber strip.
		lv_obj_set_scrollable(swatch, false);
		theme_palette_swatches[i] = swatch;
	}

	function_glyph_card = theme_preview_card(container, "appearance_function_glyphs", compact);
	lv_obj_t *glyph_row = lv_obj_create(function_glyph_card);
	lv_obj_set_size(glyph_row, lv_pct(100), 24);
	lv_obj_set_style_bg_opa(glyph_row, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(glyph_row, 0, 0);
	lv_obj_set_style_pad_all(glyph_row, 0, 0);
	lv_obj_set_style_pad_column(glyph_row, 10, 0);
	lv_obj_set_flex_flow(glyph_row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(glyph_row, LV_FLEX_ALIGN_SPACE_AROUND, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	static const lv_image_dsc_t *const glyphs[4] = {&icon_music2, &icon_play_status, &icon_wifi, &icon_equalizer};
	for (int i = 0; i < 4; i++) {
		lv_obj_t *icon = lv_image_create(glyph_row);
		lv_image_set_src(icon, glyphs[i]);
		lv_obj_add_style(icon, &theme_style_icon, 0);
		lv_obj_set_size(icon, 18, 18);
		lv_image_set_inner_align(icon, LV_IMAGE_ALIGN_CENTER);
		lv_image_set_scale(icon, (uint32_t)(LV_SCALE_NONE * 18 / LV_MAX((int)glyphs[i]->header.w,
																(int)glyphs[i]->header.h)));
		function_glyph_icons[i] = icon;
	}
	appearance_preview_refresh();
}

void appearance_init(gui_config_t *cfg) {
	const bool compact = cfg->screen_width < 360;
	lv_obj_t *container = settingsrow_page(appearance_screen, cfg, "appearance");

	// The theme card: the option's name on top, the choices below.
	lv_obj_t *card = lv_obj_create(container);
	lv_obj_set_width(card, lv_pct(100));
	lv_obj_set_height(card, LV_SIZE_CONTENT);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, compact ? 10 : 12, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, compact ? 8 : 20, 0);
	lv_obj_set_style_pad_gap(card, compact ? 8 : 18, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_event_bubble(card, true);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

	lv_obj_t *name = lv_label_create(card);
	lv_label_set_text(name, tr("appearance_theme"));
	lv_obj_add_style(name, &theme_style_text, 0);
	lv_obj_set_style_text_font(name, compact ? &font_ui_18 : &font_ui_24, 0);

	lv_obj_t *row = lv_obj_create(card);
	lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(row, 0, 0);
	lv_obj_set_style_border_width(row, 0, 0);
	lv_obj_set_style_pad_all(row, 0, 0);
	lv_obj_set_style_pad_gap(row, compact ? 4 : 14, 0);
	lv_obj_set_scrollable(row, false);
	lv_obj_set_event_bubble(row, true);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

	theme_buttons[THEME_KIND_DARK] = make_theme_choice(row, "appearance_dark", THEME_KIND_DARK, compact);
	theme_buttons[THEME_KIND_LIGHT] = make_theme_choice(row, "appearance_light", THEME_KIND_LIGHT, compact);
	theme_buttons[THEME_KIND_TOKYO_NIGHT] =
		make_theme_choice(row, "appearance_tokyo_night", THEME_KIND_TOKYO_NIGHT, compact);
	theme_buttons[THEME_KIND_AMBER_ON_BLACK] = make_theme_choice(row,
		compact ? "appearance_amber_short" : "appearance_amber_on_black", THEME_KIND_AMBER_ON_BLACK, compact);
	theme_buttons[THEME_KIND_OLED] = make_theme_choice(row, "appearance_oled", THEME_KIND_OLED, compact);
	theme_buttons[THEME_KIND_LIQUID_GLASS] =
		make_theme_choice(row, "appearance_liquid_glass", THEME_KIND_LIQUID_GLASS, compact);
	theme_buttons[THEME_KIND_COLORFUL] =
		make_theme_choice(row, "appearance_colorful", THEME_KIND_COLORFUL, compact);
	theme_buttons[THEME_KIND_CUSTOM] = make_theme_choice(row, "appearance_custom", THEME_KIND_CUSTOM, compact);

	// Which Themes/*.ini file Custom wears, the way Boot picture names its
	// picture: a row into a page that lists the card's files. A pill per
	// file crowded the theme row the moment there was more than one, and a
	// filename is not a theme name -- the page lists them without their
	// extension, under the name each palette is known by.
	settingsrow_add(container, "appearance_custom_theme", &custom_theme_value, switch_screen_cb,
					 themefilepage_screen);

	// Which artwork the whole interface wears: Default, or a folder from
	// Icons/ on the card. Like Custom theme, it opens a page of card choices;
	// keep the two card-backed selectors together in Appearance.
	settingsrow_add(container, "appearance_icon_set", &iconset_value, switch_screen_cb, iconsetpage_screen);

	// The original layout is a global override, independent of the palette.
	original_layout_switch = NULL;
	settingsrow_toggle(container, "appearance_original_layout", &original_layout_switch, original_layout_cb);
	if (theme_original_layout()) {
		lv_obj_add_state(original_layout_switch, LV_STATE_CHECKED);
	}

	// A custom palette may also wear the Tokyo-style layout; the switch sits
	// with the note it applies to and only changes what Custom dresses with,
	// never which palette is selected.
	custom_tokyo_switch = NULL;
	settingsrow_toggle(container, "appearance_custom_tokyo_layout", &custom_tokyo_switch, custom_tokyo_cb);
	if (theme_custom_tokyo_layout()) {
		lv_obj_add_state(custom_tokyo_switch, LV_STATE_CHECKED);
	}

	// Compact palette and function-matched icon previews for Tokyo Night, Amber
	// on Black and OLED. The accent picker stays here even when they are hidden.
	build_theme_previews(container, compact);

	// The accent colour, as two rows of coloured circles.
	lv_obj_t *accent_card = lv_obj_create(container);
	lv_obj_set_width(accent_card, lv_pct(100));
	lv_obj_set_height(accent_card, LV_SIZE_CONTENT);
	lv_obj_add_style(accent_card, &theme_style_card, 0);
	lv_obj_set_style_radius(accent_card, compact ? 10 : 12, 0);
	lv_obj_set_style_border_width(accent_card, 0, 0);
	lv_obj_set_style_shadow_width(accent_card, 0, 0);
	lv_obj_set_style_pad_all(accent_card, compact ? 8 : 20, 0);
	lv_obj_set_style_pad_gap(accent_card, compact ? 8 : 18, 0);
	lv_obj_set_scrollable(accent_card, false);
	lv_obj_set_event_bubble(accent_card, true);
	lv_obj_set_flex_flow(accent_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(accent_card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

	lv_obj_t *accent_name = lv_label_create(accent_card);
	lv_label_set_text(accent_name, tr("appearance_accent_colour"));
	lv_obj_add_style(accent_name, &theme_style_text, 0);
	lv_obj_set_style_text_font(accent_name, compact ? &font_ui_18 : &font_ui_24, 0);

	lv_obj_t *accent_row = lv_obj_create(accent_card);
	lv_obj_set_size(accent_row, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(accent_row, 0, 0);
	lv_obj_set_style_border_width(accent_row, 0, 0);
	lv_obj_set_style_pad_all(accent_row, 0, 0);
	// Twelve circles do not fit on one line, so the row wraps onto two of
	// six: at each size the gap is the widest that still keeps six on a line
	// (the row runs 410 and 212 pixels wide on the two panel widths).
	lv_obj_set_style_pad_gap(accent_row, compact ? 6 : 12, 0);
	lv_obj_set_scrollable(accent_row, false);
	lv_obj_set_event_bubble(accent_row, true);
	lv_obj_set_flex_flow(accent_row, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(accent_row, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	for (int i = 0; i < THEME_ACCENT_COUNT; i++) {
		btn_accent[i] = make_accent_circle(accent_row, i, compact);
	}

	appearance_compact = compact;
	btn_custom_accent = lv_btn_create(accent_card);
	lv_obj_set_size(btn_custom_accent, lv_pct(100), compact ? 36 : 48);
	lv_obj_set_style_radius(btn_custom_accent, compact ? 8 : 10, 0);
	// The row blends into the card it sits in: the shared card styles carry
	// each theme's own surface, so the background is the theme's colour on
	// every theme and repaints with the palette, and it darkens only under a
	// press. The local surface_pressed fill this replaces was baked once at
	// build -- a grey slab everywhere, and a stale grey after a theme switch.
	lv_obj_add_style(btn_custom_accent, &theme_style_card, 0);
	lv_obj_add_style(btn_custom_accent, &theme_style_card_pressed, LV_STATE_PRESSED);
	lv_obj_set_style_shadow_width(btn_custom_accent, 0, 0);
	lv_obj_set_style_pad_hor(btn_custom_accent, compact ? 10 : 14, 0);
	lv_obj_set_style_pad_gap(btn_custom_accent, compact ? 8 : 12, 0);
	lv_obj_set_flex_flow(btn_custom_accent, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(btn_custom_accent, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_add_event_cb(btn_custom_accent, open_color_picker_cb, LV_EVENT_CLICKED, NULL);

	custom_accent_swatch = lv_obj_create(btn_custom_accent);
	lv_obj_set_size(custom_accent_swatch, compact ? 20 : 28, compact ? 20 : 28);
	lv_obj_set_style_radius(custom_accent_swatch, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_border_width(custom_accent_swatch, 1, 0);
	lv_obj_set_style_border_color(custom_accent_swatch, theme()->text_secondary, 0);
	lv_obj_set_style_bg_opa(custom_accent_swatch, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(custom_accent_swatch, false);
	lv_obj_set_clickable(custom_accent_swatch, false);

	lv_obj_t *custom_lbl = lv_label_create(btn_custom_accent);
	lv_label_set_text(custom_lbl, tr("appearance_custom_colour"));
	lv_obj_add_style(custom_lbl, &theme_style_text, 0);
	lv_obj_set_style_text_font(custom_lbl, compact ? &font_ui_16 : &font_ui_20, 0);
	lv_obj_set_flex_grow(custom_lbl, 1);

	custom_accent_hex = lv_label_create(btn_custom_accent);
	lv_obj_add_style(custom_accent_hex, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(custom_accent_hex, compact ? &font_ui_16 : &font_ui_18, 0);

	// Straight under the accent, because it is what the tint is made from: the
	// same hue carried across the backgrounds, the cards and the status bar.
	settingsrow_toggle(container, "appearance_dynamic_tint", &tint_toggle, dynamic_tint_cb);
	if (theme_dynamic_tint()) {
		lv_obj_add_state(tint_toggle, LV_STATE_CHECKED);
	}

	lv_obj_t *tint_note = lv_label_create(container);
	lv_label_set_long_mode(tint_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(tint_note, lv_pct(100));
	lv_obj_add_style(tint_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(tint_note, &font_ui_22, 0);
	lv_label_set_text(tint_note, tr("appearance_dynamic_tint_note"));

	// The borderless glass: one opt-in that takes every specular rim out of
	// the theme while the frost stays. Liquid Glass alone, like the wallpaper
	// rows below it.
	borders_card = settingsrow_toggle(container, "appearance_hide_borders", &borders_toggle, hide_borders_cb);
	if (theme_glass_borders_hidden()) {
		lv_obj_add_state(borders_toggle, LV_STATE_CHECKED);
	}

	borders_note = lv_label_create(container);
	lv_label_set_long_mode(borders_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(borders_note, lv_pct(100));
	lv_obj_add_style(borders_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(borders_note, &font_ui_22, 0);
	lv_label_set_text(borders_note, tr("appearance_hide_borders_note"));

	// The background the glass sits on: the supplied art, or a picture from
	// the card's Wallpaper folder, shown on every glass surface at once. Its
	// own row rather than a pill: the name is a file name from the card.
	glass_bg_card = settingsrow_add(container, "appearance_glass_background", &glass_bg_value,
									switch_screen_cb, glassbgpage_screen);
	scrolltext_apply(glass_bg_value);
	glass_crop_card = settingsrow_add(container, "homescreen_crop_resize", &glass_crop_value,
									  glass_crop_cb, NULL);

	// How dark that background sits behind the glass -- darker to the right,
	// lighter to the left, the whole interface following the one knob.
	glass_dim_card = settingsrow_slider(container, "appearance_glass_dim", GLASS_DIM_COUNT,
										&glass_dim_value, &glass_dim_slider, glass_dim_changed_cb);
	lv_obj_add_event_cb(glass_dim_slider, glass_dim_released_cb, LV_EVENT_RELEASED, NULL);

	glass_dim_note = lv_label_create(container);
	lv_label_set_long_mode(glass_dim_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(glass_dim_note, lv_pct(100));
	lv_obj_add_style(glass_dim_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(glass_dim_note, &font_ui_22, 0);
	lv_label_set_text(glass_dim_note, tr("appearance_glass_dim_note"));

	// The blurred-artwork background: the current album's cover, blurred, behind
	// the menus and lists in place of the wallpaper. Liquid Glass alone, like the
	// wallpaper rows above it; the same dim knob darkens it too.
	glass_artwork_card = settingsrow_toggle(container, "appearance_glass_artwork", &glass_artwork_toggle, glass_artwork_cb);
	if (glassbg_artwork_enabled()) {
		lv_obj_add_state(glass_artwork_toggle, LV_STATE_CHECKED);
	}
	glass_artwork_note = lv_label_create(container);
	lv_label_set_long_mode(glass_artwork_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(glass_artwork_note, lv_pct(100));
	lv_obj_add_style(glass_artwork_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(glass_artwork_note, &font_ui_22, 0);
	lv_label_set_text(glass_artwork_note, tr("appearance_glass_artwork_note"));

	settingsrow_toggle(container, "appearance_hide_home_heading", &main_menu_heading_toggle, main_menu_heading_cb);
	if (main_menu_hide_heading()) lv_obj_add_state(main_menu_heading_toggle, LV_STATE_CHECKED);

	main_menu_icons_card = settingsrow_toggle_slider(container, "appearance_main_menu_icons_only", MAIN_MENU_ICON_SCALE_STEPS,
									 &main_menu_icons_toggle, &main_menu_icon_scale_value, &main_menu_icon_scale_slider,
									 main_menu_icons_cb, main_menu_icon_scale_cb);
	lv_slider_set_value(main_menu_icon_scale_slider, (main_menu_icon_scale() - MAIN_MENU_ICON_SCALE_MIN) / MAIN_MENU_ICON_SCALE_STEP, LV_ANIM_OFF);
	main_menu_icon_scale_show();
	settingsrow_toggle_slider_expanded(main_menu_icons_card, main_menu_icons_only());
	if (main_menu_icons_only()) lv_obj_add_state(main_menu_icons_toggle, LV_STATE_CHECKED);

	// Unified Swipe Gesture settings with live 5-direction assignment overview.
	lv_obj_t *gesture_card = theme_preview_card(container, "appearance_gestures_title", compact);
	gesture_map_label = lv_label_create(gesture_card);
	lv_label_set_long_mode(gesture_map_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(gesture_map_label, lv_pct(100));
	lv_obj_add_style(gesture_map_label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(gesture_map_label, compact ? &font_ui_14 : &font_ui_20, 0);
	lv_obj_set_style_text_line_space(gesture_map_label, compact ? 3 : 5, 0);

	lv_obj_t *qp_edge_row;
	settingsrow_pills(container, "appearance_quickpanel_edge", &qp_edge_row);
	qp_edge_pill[0] = settingsrow_pill(qp_edge_row, "appearance_edge_bottom", 0, qp_edge_pick_cb);
	qp_edge_pill[1] = settingsrow_pill(qp_edge_row, "appearance_edge_top", 1, qp_edge_pick_cb);

	lv_obj_t *top_swipe_row;
	settingsrow_pills(container, "appearance_top_swipe_action", &top_swipe_row);
	top_swipe_pill[0] = settingsrow_pill(top_swipe_row, "equaliser", GESTURE_TOP_EQ, top_swipe_pick_cb);
	top_swipe_pill[1] = settingsrow_pill(top_swipe_row, "cover_flow", GESTURE_TOP_COVERFLOW, top_swipe_pick_cb);
	top_swipe_pill[2] = settingsrow_pill(top_swipe_row, "appearance_action_quickpanel", GESTURE_TOP_QUICKPANEL, top_swipe_pick_cb);
	top_swipe_pill[3] = settingsrow_pill(top_swipe_row, "appearance_action_off", GESTURE_TOP_OFF, top_swipe_pick_cb);

	settingsrow_toggle(container, "appearance_swipe_up_home", &swipe_up_home_toggle, swipe_up_home_cb);
	if (gestures_swipe_up_home()) {
		lv_obj_add_state(swipe_up_home_toggle, LV_STATE_CHECKED);
	}
	lv_obj_t *swipe_up_home_note = lv_label_create(container);
	lv_label_set_long_mode(swipe_up_home_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(swipe_up_home_note, lv_pct(100));
	lv_obj_add_style(swipe_up_home_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(swipe_up_home_note, &font_ui_22, 0);
	lv_label_set_text(swipe_up_home_note, tr("appearance_swipe_up_home_note"));

	settingsrow_toggle(container, "appearance_right_edge_player", &right_edge_player_toggle, right_edge_player_cb);
	if (gestures_right_edge_player()) {
		lv_obj_add_state(right_edge_player_toggle, LV_STATE_CHECKED);
	}
	lv_obj_t *right_edge_player_note = lv_label_create(container);
	lv_label_set_long_mode(right_edge_player_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(right_edge_player_note, lv_pct(100));
	lv_obj_add_style(right_edge_player_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(right_edge_player_note, &font_ui_22, 0);
	lv_label_set_text(right_edge_player_note, tr("appearance_right_edge_player_note"));

	lv_obj_t *hs_swipe_row;
	settingsrow_pills(container, "homescreen_player_swipe", &hs_swipe_row);
	hs_swipe_pill[0] = settingsrow_pill(hs_swipe_row, "homescreen_swipe_off", 0, hs_swipe_pick_cb);
	hs_swipe_pill[1] = settingsrow_pill(hs_swipe_row, "homescreen_swipe_down", 1, hs_swipe_pick_cb);
	hs_swipe_pill[2] = settingsrow_pill(hs_swipe_row, "homescreen_swipe_right", 2, hs_swipe_pick_cb);
	hs_swipe_pill[3] = settingsrow_pill(hs_swipe_row, "homescreen_swipe_left", 3, hs_swipe_pick_cb);
	hs_swipe_pill[4] = settingsrow_pill(hs_swipe_row, "homescreen_swipe_up", 4, hs_swipe_pick_cb);

	settingsrow_toggle(container, "appearance_home_books", &main_menu_books_toggle, main_menu_books_cb);
	if (main_menu_books()) lv_obj_add_state(main_menu_books_toggle, LV_STATE_CHECKED);
	settingsrow_toggle(container, "appearance_home_browse", &main_menu_browse_toggle, main_menu_browse_cb);
	if (main_menu_browse()) lv_obj_add_state(main_menu_browse_toggle, LV_STATE_CHECKED);

	// Which picture the next power-on shows. Unlike every other choice on this
	// page, it also goes into the flash marker the boot script reads, so it
	// takes effect at the next boot and not a moment before.
	lv_obj_t *boot_card = lv_obj_create(container);
	lv_obj_set_width(boot_card, lv_pct(100));
	lv_obj_set_height(boot_card, LV_SIZE_CONTENT);
	lv_obj_add_style(boot_card, &theme_style_card, 0);
	lv_obj_set_style_radius(boot_card, compact ? 10 : 12, 0);
	lv_obj_set_style_border_width(boot_card, 0, 0);
	lv_obj_set_style_shadow_width(boot_card, 0, 0);
	lv_obj_set_style_pad_all(boot_card, compact ? 8 : 20, 0);
	lv_obj_set_style_pad_gap(boot_card, compact ? 8 : 18, 0);
	lv_obj_set_scrollable(boot_card, false);
	lv_obj_set_event_bubble(boot_card, true);
	lv_obj_set_flex_flow(boot_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(boot_card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

	lv_obj_t *boot_name = lv_label_create(boot_card);
	lv_label_set_text(boot_name, tr("appearance_boot_screen"));
	lv_obj_add_style(boot_name, &theme_style_text, 0);
	lv_obj_set_style_text_font(boot_name, compact ? &font_ui_18 : &font_ui_24, 0);

	lv_obj_t *boot_row = lv_obj_create(boot_card);
	lv_obj_set_size(boot_row, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(boot_row, 0, 0);
	lv_obj_set_style_border_width(boot_row, 0, 0);
	lv_obj_set_style_pad_all(boot_row, 0, 0);
	lv_obj_set_style_pad_gap(boot_row, compact ? 6 : 14, 0);
	lv_obj_set_scrollable(boot_row, false);
	lv_obj_set_event_bubble(boot_row, true);
	// Wrapped like the clock row: four pills, two of them long words, do not
	// fit across one line on either panel, and a pill that does not fit is
	// drawn off the card rather than shrunk.
	lv_obj_set_flex_flow(boot_row, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(boot_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

	btn_boot[BOOTLOGO_STOCK] = make_boot_choice(boot_row, "Stock", BOOTLOGO_STOCK, compact);
	btn_boot[BOOTLOGO_RETROSPACE] = make_boot_choice(boot_row, "Retrospace", BOOTLOGO_RETROSPACE, compact);
	btn_boot[BOOTLOGO_SPACE] = make_boot_choice(boot_row, "Space", BOOTLOGO_SPACE, compact);
	btn_boot[BOOTLOGO_TRAVELLING] =
		make_boot_choice(boot_row, "Travelling in space", BOOTLOGO_TRAVELLING, compact);
	btn_boot[BOOTLOGO_CUSTOM] = make_boot_choice(boot_row, tr("appearance_boot_custom"), BOOTLOGO_CUSTOM, compact);

	// How bright the panel is while that picture is on it. Same marker, same
	// next-boot timing, so it belongs with the picture rather than with the
	// live Screen brightness slider.
	settingsrow_slider(container, "appearance_boot_brightness", BOOT_LIGHT_COUNT, &boot_light_value,
					   &boot_light_slider, boot_light_changed_cb);
	lv_obj_add_event_cb(boot_light_slider, boot_light_released_cb, LV_EVENT_RELEASED, NULL);
	boot_light_show();
	lv_obj_t *boot_light_note = lv_label_create(container);
	lv_label_set_long_mode(boot_light_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(boot_light_note, lv_pct(100));
	lv_obj_add_style(boot_light_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(boot_light_note, &font_ui_22, 0);
	lv_label_set_text(boot_light_note, tr("appearance_boot_brightness_note"));

	// Which picture "Custom" means, and the way to it. Its own row rather
	// than a fifth pill with a name on it: the name is a file name from the
	// card, and a pill long enough to hold one would push the others off a
	// 240 px panel.
	settingsrow_add(container, "appearance_boot_picture", &boot_picture_value, switch_screen_cb,
					bootpicpage_screen);

	// Where the clock sits in the status bar.
	lv_obj_t *clock_card = lv_obj_create(container);
	lv_obj_set_width(clock_card, lv_pct(100));
	lv_obj_set_height(clock_card, LV_SIZE_CONTENT);
	lv_obj_add_style(clock_card, &theme_style_card, 0);
	lv_obj_set_style_radius(clock_card, compact ? 10 : 12, 0);
	lv_obj_set_style_border_width(clock_card, 0, 0);
	lv_obj_set_style_shadow_width(clock_card, 0, 0);
	lv_obj_set_style_pad_all(clock_card, compact ? 8 : 20, 0);
	lv_obj_set_style_pad_gap(clock_card, compact ? 8 : 18, 0);
	lv_obj_set_scrollable(clock_card, false);
	lv_obj_set_event_bubble(clock_card, true);
	lv_obj_set_flex_flow(clock_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(clock_card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

	lv_obj_t *clock_name = lv_label_create(clock_card);
	lv_label_set_text(clock_name, tr("appearance_clock_position"));
	lv_obj_add_style(clock_name, &theme_style_text, 0);
	lv_obj_set_style_text_font(clock_name, compact ? &font_ui_18 : &font_ui_24, 0);

	lv_obj_t *clock_row = lv_obj_create(clock_card);
	lv_obj_set_size(clock_row, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(clock_row, 0, 0);
	lv_obj_set_style_border_width(clock_row, 0, 0);
	lv_obj_set_style_pad_all(clock_row, 0, 0);
	lv_obj_set_style_pad_gap(clock_row, compact ? 4 : 10, 0);
	lv_obj_set_scrollable(clock_row, false);
	lv_obj_set_event_bubble(clock_row, true);
	// Wrapped, not a single line: four pills of translated words do not fit
	// across 480 pixels in every language, and one that does not fit is drawn
	// off the card rather than shrunk.
	lv_obj_set_flex_flow(clock_row, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(clock_row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

	btn_clock[TOPBAR_CLOCK_LEFT] = make_clock_choice(clock_row, "left", TOPBAR_CLOCK_LEFT, compact);
	btn_clock[TOPBAR_CLOCK_CENTER] = make_clock_choice(clock_row, "centre", TOPBAR_CLOCK_CENTER, compact);
	btn_clock[TOPBAR_CLOCK_RIGHT] = make_clock_choice(clock_row, "right", TOPBAR_CLOCK_RIGHT, compact);
	btn_clock[TOPBAR_CLOCK_HIDDEN] = make_clock_choice(clock_row, "hide", TOPBAR_CLOCK_HIDDEN, compact);

	// How big the text on every page is: secondary lines, notes, clocks and
	// counters. See fonts.c for which sizes change and by how much.
	lv_obj_t *text_size_pills;
	settingsrow_pills(container, "appearance_text_size", &text_size_pills);
	text_size_pill[FONTS_TEXT_SMALL] =
		settingsrow_pill(text_size_pills, "appearance_text_small", FONTS_TEXT_SMALL, text_size_cb);
	text_size_pill[FONTS_TEXT_NORMAL] =
		settingsrow_pill(text_size_pills, "appearance_text_normal", FONTS_TEXT_NORMAL, text_size_cb);
	text_size_pill[FONTS_TEXT_LARGE] =
		settingsrow_pill(text_size_pills, "appearance_text_large", FONTS_TEXT_LARGE, text_size_cb);

	// The face of the whole interface, right under the size of it: the two are
	// the same decision taken twice. The row wraps -- there can be eight
	// families now and a cardful later -- and a family's name is not
	// translated: it is its name.
	// Per-section font picker: UI, Clock, Now Playing, Lyrics.
	lv_obj_t *font_sec_row;
	lv_obj_t *font_card = settingsrow_pills(container, "appearance_font", &font_sec_row);
	font_section_pill[FONT_SECTION_UI] =
		settingsrow_pill(font_sec_row, "appearance_font_section_ui", FONT_SECTION_UI, font_section_pick_cb);
	font_section_pill[FONT_SECTION_CLOCK] =
		settingsrow_pill(font_sec_row, "appearance_font_section_clock", FONT_SECTION_CLOCK, font_section_pick_cb);
	font_section_pill[FONT_SECTION_PLAYER] =
		settingsrow_pill(font_sec_row, "appearance_font_section_player", FONT_SECTION_PLAYER, font_section_pick_cb);
	font_section_pill[FONT_SECTION_LYRICS] =
		settingsrow_pill(font_sec_row, "appearance_font_section_lyrics", FONT_SECTION_LYRICS, font_section_pick_cb);

	font_summary_label = lv_label_create(font_card);
	lv_label_set_long_mode(font_summary_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(font_summary_label, lv_pct(100));
	lv_obj_add_style(font_summary_label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(font_summary_label, compact ? &font_ui_14 : &font_ui_18, 0);
	lv_obj_set_style_text_line_space(font_summary_label, compact ? 2 : 4, 0);

	font_pills = lv_obj_create(font_card);
	lv_obj_set_size(font_pills, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(font_pills, 0, 0);
	lv_obj_set_style_border_width(font_pills, 0, 0);
	lv_obj_set_style_pad_all(font_pills, 0, 0);
	lv_obj_set_style_pad_gap(font_pills, compact ? 5 : 10, 0);
	lv_obj_set_scrollable(font_pills, false);
	lv_obj_set_event_bubble(font_pills, true);
	lv_obj_set_flex_flow(font_pills, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(font_pills, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);

	lv_obj_t *font_note = lv_label_create(container);
	lv_label_set_long_mode(font_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(font_note, lv_pct(100));
	lv_obj_add_style(font_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(font_note, &font_ui_22, 0);
	lv_label_set_text(font_note, tr("appearance_font_note"));
	settingsrow_action(container, "appearance_font_rescan", font_rescan_sd_cb, NULL);
	lv_obj_t *font_rescan_note = lv_label_create(container);
	lv_label_set_long_mode(font_rescan_note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(font_rescan_note, lv_pct(100));
	lv_obj_add_style(font_rescan_note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(font_rescan_note, &font_ui_22, 0);
	lv_label_set_text(font_rescan_note, tr("appearance_font_rescan_note"));

	// Whether the status bar prints the charge as a number as well as drawing it.
	settingsrow_toggle(container, "appearance_battery_percentage", &battery_percent_toggle, battery_percent_cb);
	if (config_get_int("screen", "battery_percent", 1) != 0) {
		lv_obj_add_state(battery_percent_toggle, LV_STATE_CHECKED);
	}

	// Rounds off the four corners of the screen, over every page and overlay,
	// and how far: the slider is under the switch while they are on. It starts
	// at 16 px, sized to the 2" panel's glass, and goes down to a hint of a
	// corner for a shell that reads squarer than that.
	rounded_corners_card = settingsrow_toggle_slider(container, "appearance_rounded_corners", CORNER_STEPS, &rounded_corners_toggle, &corner_radius_value, &corner_radius_slider, rounded_corners_cb, corner_radius_cb);
	lv_slider_set_value(corner_radius_slider, corner_step_of(corners_radius()), LV_ANIM_OFF);
	lv_obj_set_state(rounded_corners_toggle, LV_STATE_CHECKED, corners_enabled());
	corner_radius_show();
	settingsrow_toggle_slider_expanded(rounded_corners_card, corners_enabled());

	font_pills_rebuild();
	refresh_gesture_controls();

	refresh_buttons();
	refresh_boot_buttons();
	refresh_boot_picture();
	refresh_clock_buttons();
	refresh_accent_buttons();
	refresh_text_size_pills();
	refresh_custom_theme_value();
	refresh_iconset_value();
	glass_bg_show();
	glass_dim_show();
	theme_register_refresh(refresh_buttons);
	theme_register_refresh(refresh_boot_buttons);
	theme_register_refresh(refresh_text_size_pills);
	theme_register_refresh(refresh_clock_buttons);
	theme_register_refresh(refresh_accent_buttons);
	theme_register_refresh(refresh_font_pills);
	theme_register_refresh(refresh_gesture_controls);
	theme_register_refresh(appearance_preview_refresh);

	// The card's fonts again on every visit: one copied over the USB cable
	// while the player was running is offered the next time this page comes
	// up, and one whose card has been pulled out is gone from the row. The
	// two card-content rows re-read their names the same way, because the
	// pages they open change them.
	lv_obj_add_event_cb(appearance_screen, font_pills_reload_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(appearance_screen, gesture_controls_reload_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(appearance_screen, boot_card_refresh_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(appearance_screen, custom_card_refresh_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(appearance_screen, card_rows_refresh_cb, LV_EVENT_SCREEN_LOADED, NULL);
}
