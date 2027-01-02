#include "quickpanel.h"

#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/statvfs.h>

#include "src/gui/wireless/airplay.h"
#include "src/gui/bluetooth/btreceiversession.h"
#include "src/gui/bluetooth/btreceiverpage.h"
#include "src/gui/bluetooth/btsettings.h"
#include "src/gui/nowplaying/coverflow.h"
#include "src/gui/shell/confirm.h"
#include "src/gui/board_profile.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/shell/gestures.h"
#include "src/gui/shell/edge_lock.h"
#include "src/gui/shell/gui.h"
#include "src/gui/shell/icons.h"
#include "src/gui/settings/musicsettings.h"
#include "src/gui/settings/ota_auto.h"
#include "src/gui/settings/powersettings.h"
#include "src/gui/shell/powermenu.h"
#include "src/gui/audio/peqpage.h"
#include "src/gui/library/audiobooks.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/scrolltext.h"
#include "src/gui/streaming/podcastpage.h"
#include "src/gui/wireless/dlna.h"
#include "src/gui/wireless/niihub.h"
#include "src/gui/wireless/sonixlink.h"
#include "src/gui/wireless/wifitransfer.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/glassbg.h"
#include "src/gui/shell/glasswallpaper.h"
#include "src/system/playback/audiobook.h"
#include "src/system/streaming/podcast.h"
#include "src/system/streaming/podcastcache.h"
#include "src/system/streaming/podcastsubs.h"
#include "src/system/bluetooth/btreceiver.h"
#include "src/system/audio/usbdac.h"
#include "src/system/net/wifitransfer.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/topbar.h"
#include "src/gui/shell/toast.h"
#include "src/gui/wireless/wifisettings.h"
#include "src/system/remote/airplay.h"
#include "src/system/audio/alsa-controls.h"
#include "src/system/bluetooth/bluetooth.h"
#include "src/system/core/config.h"
#include "src/system/playback/device_state.h"
#include "src/system/core/lang.h"
#include "src/gui/tools/extpluginspage.h"
#include "src/gui/settings/opmodepage.h"
#include "src/system/addons/extplugins.h"
#include "src/system/addons/addons.h"
#include "src/system/device/opmode.h"
#include "src/system/library/library.h"
#include "src/system/audio/eq.h"
#include "src/system/audio/replaygain.h"
#include "src/system/device/led.h"
#include "src/system/device/system.h"
#include "src/system/playback/playlist.h"
#include "src/system/playback/sleeptimer.h"
#include "src/system/device/power.h"
#include "src/system/streaming/qobuzcache.h"
#include "src/system/streaming/qobuzsync.h"
#include "src/system/streaming/subsonicdl.h"
#include "src/system/streaming/subsonicstream.h"
#include "src/system/streaming/ytmusic.h"
#include "src/gui/streaming/jellyfinpage.h"
#include "src/system/streaming/jellyfin.h"
#include "src/system/streaming/jellyfincache.h"
#include "src/gui/streaming/soundcloudpage.h"
#include "src/system/streaming/soundcloud.h"
#include "src/system/streaming/soundcloudcache.h"
#include "src/system/streaming/tidalcache.h"
#include "src/system/streaming/tidalsync.h"
#include "src/system/streaming/radio.h"
#include "src/system/remote/dlna.h"
#include "src/system/remote/sonixlink.h"
#include "src/system/net/wifi.h"

#define PANEL_ANIM_MS 180
#define PANEL_POLL_MS 700

// Three labeled round quick controls to a single row per page. Each tile holds
// the round toggle button and a scrolling label underneath so names stay
// readable at a glance even when translated into longer Vietnamese phrases.
#define CIRCLE_BUTTON_SIZE 76
#define CIRCLE_BUTTON_GAP 14
#define QP_BUTTONS_PER_LINE 3

// How the sheet divides the screen up: the status bar, a strip for the grabber
// under it, a small gap, and the rest split evenly between the two cards. The
// leftover space goes to the cards rather than around them, or on a 720 px panel
// everything sits high.
//
// The grabber is at the top because that is the edge the sheet is dragged back
// out by: it comes up from the bottom of the screen like the stock firmware's,
// and a line at its foot would invite the one drag that does nothing.
#define CARD_PADDING 20
#define HINT_STRIP_H 52 // room above the cards for the grabber
#define CARD_TOP_GAP 12 // between the status bar and the first card
#define CARD_GAP 16	   // between the two cards
#define CARD_ROW_GAP 12 // between the blocks inside the controls card
#define DOTS_ROOM 24	// added under the slider when the card has more than one page
#define LEVEL_ROW_H 44

// Runtime copies: the V1 still shows four controls per line, but at a size a
// 240 px card can actually hold.  Keeping four columns preserves the existing
// eight-button/two-line interaction instead of turning it into a four-line
// block which cannot coexist with the level row and now-playing on a 320 px
// panel.
static bool qp_compact;
static bool qp_v3;
static int circle_button_size = CIRCLE_BUTTON_SIZE;
static int circle_button_gap = CIRCLE_BUTTON_GAP;
static int qp_buttons_per_line = QP_BUTTONS_PER_LINE;
static int card_padding = CARD_PADDING;
static int hint_strip_h = HINT_STRIP_H;
static int card_top_gap = CARD_TOP_GAP;
static int card_gap = CARD_GAP;
static int card_row_gap = CARD_ROW_GAP;
static int dots_room = DOTS_ROOM;
static int level_row_h = LEVEL_ROW_H;
// The first rail is brightness by default, or volume or Soundfield width in
// single-slider mode. Both mode always uses brightness first and a separate
// volume rail second.
static bool level_is_volume; // the legacy mirror of a volume rail
static bool level_both;
static int panel_pad_top;
static int panel_pad_bottom = 8;
static int np_card_h_rest;

// The sheet's own padding. The cards are aligned inside the content area, so
// every y below is measured from there and not from the top of the screen;
// measuring from the screen puts the close line over the second card.
#define PANEL_PAD_TOP(cfg) ((cfg)->padding + 8)
#define PANEL_PAD_BOTTOM 8

static lv_obj_t *veil;	// dims the page still showing while the sheet is part-way in
static lv_obj_t *panel; // the full-screen sheet, parked below the bottom edge
static lv_obj_t *level_slider;
static lv_obj_t *level_icon; // the sun, or the speaker the volume is at
static lv_obj_t *volume_slider, *volume_icon;
static lv_obj_t *mseb_btn, *eq_btn;
static lv_obj_t *wifi_btn, *bt_btn;
static lv_obj_t *fade_btn, *gain_btn;
static lv_obj_t *airplay_btn;
static lv_obj_t *lineout_btn;
static lv_obj_t *sonixlink_btn;
static lv_obj_t *peq_btn;
static lv_obj_t *peq_profile_btn;
static lv_obj_t *dlna_btn;
static lv_obj_t *sleep_music_btn;
static lv_obj_t *sleep_audiobook_btn;
static lv_obj_t *sleep_podcast_btn;
static lv_obj_t *wifi_transfer_btn;
static lv_obj_t *gapless_btn;
static lv_obj_t *airplane_btn, *crossfeed_btn, *soundfield_btn, *replaygain_btn, *mono_btn;
static lv_obj_t *keylock_btn, *led_btn, *rotate_btn, *screen_off_btn, *power_btn;
static lv_obj_t *tile_box[QP_BTN_COUNT];
static lv_obj_t *tile_lbl[QP_BTN_COUNT];
static int qp_tile_w = 80;
static int qp_tile_h = 80;
static int qp_tile_label_h = 18;
static char qp_sd_root[256];

// ---------------------------------------------------------------------------
// Which buttons the panel carries, and where
//
// Kept as names rather than as indices so that adding a button later joins a
// saved layout instead of shifting everything after it. The grid and the list
// of the ones left out together account for every button exactly once,
// whatever the config file says.
// ---------------------------------------------------------------------------

// Two tables and not one struct of pairs, because the two columns are read by
// different things and only one of them is text. The keys are what the config
// file carries and must never be retranslated or renamed; the tags are what the
// settings page puts on screen, and they reach tr() through
// quickpanel_button_tag(), a hop the string extractor cannot follow -- so
// button_tag is named in tools/extract_strings.py's TABLES, and the keys stay
// out of the language files where they never belonged.
static const char *const button_key[QP_BTN_COUNT] = {
	[QP_BTN_WIFI] = "wifi",
	[QP_BTN_BLUETOOTH] = "bluetooth",
	[QP_BTN_AIRPLAY] = "airplay",
	[QP_BTN_MSEB] = "mseb",
	[QP_BTN_EQ] = "eq",
	[QP_BTN_FADE] = "fade",
	[QP_BTN_GAIN] = "gain",
	[QP_BTN_LINEOUT] = "lineout",
	[QP_BTN_SONIXLINK] = "sonixlink",
	[QP_BTN_PEQ] = "peq",
	[QP_BTN_DLNA] = "dlna",
	[QP_BTN_SLEEP_MUSIC] = "sleep_music",
	[QP_BTN_SLEEP_AUDIOBOOK] = "sleep_audiobook",
	[QP_BTN_SLEEP_PODCAST] = "sleep_podcast",
	[QP_BTN_WIFI_TRANSFER] = "wifi_transfer",
	[QP_BTN_GAPLESS] = "gapless",
	[QP_BTN_PEQ_PROFILE] = "peq_profile",
	[QP_BTN_AIRPLANE] = "airplane",
	[QP_BTN_CROSSFEED] = "crossfeed",
	[QP_BTN_SOUNDFIELD] = "soundfield",
	[QP_BTN_REPLAYGAIN] = "replaygain",
	[QP_BTN_MONO] = "mono",
	[QP_BTN_KEYLOCK] = "keylock",
	[QP_BTN_LED] = "led",
	[QP_BTN_ROTATE] = "rotate",
	[QP_BTN_SCREEN_OFF] = "screen_off",
	[QP_BTN_POWER] = "power",
};

static const char *const button_tag[QP_BTN_COUNT] = {
	[QP_BTN_WIFI] = "wi_fi",
	[QP_BTN_BLUETOOTH] = "bluetooth",
	[QP_BTN_AIRPLAY] = "airplay",
	[QP_BTN_MSEB] = "mseb",
	[QP_BTN_EQ] = "equaliser",
	[QP_BTN_FADE] = "fade",
	[QP_BTN_GAIN] = "gain",
	[QP_BTN_LINEOUT] = "quickpanel_line_out",
	[QP_BTN_SONIXLINK] = "sonixlink",
	[QP_BTN_PEQ] = "peq",
	[QP_BTN_DLNA] = "dlna",
	[QP_BTN_SLEEP_MUSIC] = "quickpanel_sleep_music",
	[QP_BTN_SLEEP_AUDIOBOOK] = "quickpanel_sleep_audiobook",
	[QP_BTN_SLEEP_PODCAST] = "quickpanel_sleep_podcast",
	[QP_BTN_WIFI_TRANSFER] = "wifitransfer_title",
	[QP_BTN_GAPLESS] = "musicsettings_gapless_playback",
	[QP_BTN_PEQ_PROFILE] = "peq_profile",
	[QP_BTN_AIRPLANE] = "quickpanel_airplane_mode",
	[QP_BTN_CROSSFEED] = "musicsettings_crossfeed",
	[QP_BTN_SOUNDFIELD] = "musicsettings_soundfield",
	[QP_BTN_REPLAYGAIN] = "musicsettings_replay_gain",
	[QP_BTN_MONO] = "musicsettings_mono_audio",
	[QP_BTN_KEYLOCK] = "quickpanel_key_lock",
	[QP_BTN_LED] = "power_led_on",
	[QP_BTN_ROTATE] = "settings_rotate_screen",
	[QP_BTN_SCREEN_OFF] = "power_screen_off",
	[QP_BTN_POWER] = "quickpanel_power_menu",
};

static uint8_t slots[QP_SLOT_COUNT];  // the grid, QP_BTN_NONE where it is empty
static uint8_t hidden[QP_BTN_COUNT]; // the buttons that are not in the grid
static uint8_t hidden_n;
static bool order_loaded;

// Set while a long press opens a page, so the click that ends the same press
// does not also toggle the effect.
static bool long_press_consumed;
static bool panel_open;
static int panel_h;

// Interactive drag state: where the sheet was when the finger went down.
static bool drag_active;
static int drag_from_y;
static uint32_t drag_begin_ms;

// A gesture this fast decides by its direction rather than by how far it got.
//
// A flick is short: the finger goes down, snaps a hundred pixels and is gone,
// and that never reaches the quarter of a screen a deliberate drag is measured
// against -- so the sheet followed the finger and then snapped back, which from
// the outside is a control centre that ignores a quick swipe. The floor keeps
// the wobble of a tap out of it.
#define FLICK_MIN_PX 40
#define FLICK_SPEED_PX_S 500

// How far a drag has to travel before the release opens or closes rather than
// snapping back: a quarter of the panel on each board, so the same gesture
// decides the same way on the 720-tall R3 Pro II and the 320-tall V1. The V1's
// figure is its own and not 180 scaled down by eye -- a full-height sheet pulled
// up from the bottom edge is the one gesture that has to be comfortable on a
// screen two and a quarter inches tall.
#define DRAG_COMMIT_PX 180   // a quarter of 720
#define DRAG_COMMIT_V1 80    // a quarter of 320

// Where the sheet waits while it is not up: a screen below the bottom edge when
// it rises from there, a screen above the top edge when it comes down from the
// status bar. Which of the two is the setting in gestures.h.
static int parked_y(void) { return gestures_stock() ? panel_h : -panel_h; }

// The pull up from the bottom edge, which is the way in.
//
// How close to the edge the press has to land; how far it has to travel before
// the sheet starts following it; and how far it has to have travelled by the
// time it lifts, for a swipe too quick for the timer to have caught the middle
// of -- the same rule as the flick above, in the other direction.
#define QP_EDGE_H 24
#define QP_EDGE_COMMIT_PX 6
#define QP_EDGE_FLICK_PX 24

// LVGL sends the input device a PRESSED and a RELEASED but nothing for the
// travel in between, so a finger that is down is followed from a timer. It runs
// only while one is.
#define QP_EDGE_POLL_MS 12

// ---------------------------------------------------------------------------
// The pages of the controls card
//
// The panel holds up to QP_SLOT_COUNT round buttons, QP_SLOT_VISIBLE to a page.
// The first page is the card as it has always been -- two lines of four. When
// the panel holds more than one page's worth, the card becomes a row of pages
// that is swiped sideways, one page to a swipe, with a pair of dots under the
// slider saying which page is showing. A tap on the dots turns the page too,
// for a thumb that would rather not swipe. The slider and the now-playing card
// do not move: only the buttons do.
//
// The sheet always comes in on the first page, as Android's does, so the
// buttons that were put there are the ones under the thumb every time.
//
// The page is a plain LVGL scroll with a snap and no momentum: the finger moves
// the row, and on release it settles on the nearer page. Presses bubble up to
// the sheet as everywhere else, so a drag that is clearly vertical still
// carries the whole sheet away (see panel_drag_cb) -- the direction the first
// few pixels travel decides which of the two it is.
// ---------------------------------------------------------------------------

static lv_obj_t *controls_card;
static lv_obj_t *np_card;
static lv_obj_t *pages_view;				// the window the pages slide in
static lv_obj_t *page_row[QP_PAGE_COUNT]; // a page: QP_SLOT_VISIBLE buttons, two lines of four
static lv_obj_t *level_row;
static lv_obj_t *volume_row;
static int normal_page_h;

// Edit mode: the tiles are rearranged in place (see the note over edit_set).
static bool edit_mode;
static int edit_sel = QP_BTN_NONE; // the tile that has been picked up, or none
static lv_obj_t *edit_overlay;	   // catches the taps over the pages while editing
static lv_obj_t *edit_done;		   // takes the slider's place while editing
static void edit_set(bool on);
static lv_obj_t *page_dots; // the strip under the slider, and a tap target
static lv_obj_t *page_dot[QP_PAGE_COUNT];
static lv_obj_t *grabber; // the line the sheet is dragged out by
static int card_h_rest;		   // controls card height with a single page
static int card_top;		   // the controls card's top, in the arrangement in force
static int card_top_classic; // ... and in each of the two
static int card_top_stock;
static int bar_clear;        // where the status bar ends, inside the sheet's padding
static int placed_scheme = -1; // the arrangement the cards and grabber are placed for
static int card_h_base;		   // the controls card's height at rest, dots room included
static int page_w;			   // the width of a page, which is the width the card has inside its padding
static int pages_used = 1;	   // pages that hold at least one button
static int page_now;		   // the page showing

// Set once a press has moved the sheet, so the click that ends the same press
// does not also turn the page from its dots.
static bool press_dragged;

// System, audio source & background thermal card widgets (replaces the old
// mini-player card in Control Centre).
enum {
	QP_BG_WIFI = 0,
	QP_BG_BT,
	QP_BG_NIIHUB,
	QP_BG_SONIXLINK,
	QP_BG_TRANSFER,
	QP_BG_AIRPLAY,
	QP_BG_DLNA,
	QP_BG_BTREC,
	QP_BG_HIGHGAIN,
	QP_BG_YT_KEEPALIVE,
	QP_BG_OTA_AUTO,
	QP_BG_COUNT,
};

static lv_obj_t *sys_ota_row;
static lv_obj_t *sys_ota_lbl;
static lv_obj_t *sys_ota_view_btn;
static lv_obj_t *sys_ota_view_lbl;
static lv_obj_t *sys_ota_skip_btn;
static lv_obj_t *sys_ota_skip_lbl;

static lv_obj_t *sys_ram_title;
static lv_obj_t *sys_ram_val;
static lv_obj_t *sys_ram_bar;
static lv_obj_t *sys_sd_title;
static lv_obj_t *sys_sd_val;
static lv_obj_t *sys_sd_bar;
static lv_obj_t *sys_src_row;
static lv_obj_t *sys_src_tag;
static lv_obj_t *sys_src_val;
static lv_obj_t *sys_opmode_row;
static lv_obj_t *sys_opmode_tag;
static lv_obj_t *sys_opmode_val;
static lv_obj_t *sys_bg_hdr;
static lv_obj_t *sys_bg_wrap;
static lv_obj_t *sys_bg_none;
static lv_obj_t *sys_bg_none_lbl;
#define QP_EXT_MAX 8

static lv_obj_t *sys_bg_pill[QP_BG_COUNT];
static lv_obj_t *sys_bg_pill_lbl[QP_BG_COUNT];
static lv_obj_t *sys_ext_pill[QP_EXT_MAX];
static lv_obj_t *sys_ext_pill_lbl[QP_EXT_MAX];
static char sys_ext_id[QP_EXT_MAX][48];
static char sys_ext_pending_id[48];
static uint32_t sys_last_stats_ms;
static lv_timer_t *poll_timer;

bool quickpanel_is_open(void) { return panel_open; }

// ---------------------------------------------------------------------------
// System status, audio source & active background services (thermal monitor)
// ---------------------------------------------------------------------------

static bool read_ram_usage_mb(unsigned long *used_mb, unsigned long *total_mb, int *pct) {
	FILE *f = fopen("/proc/meminfo", "r");
	if (!f) {
		return false;
	}
	unsigned long mem_total = 0, mem_avail = 0, mem_free = 0, buffers = 0, cached = 0;
	bool has_avail = false;
	char line[160];
	while (fgets(line, sizeof(line), f)) {
		unsigned long v = 0;
		if (sscanf(line, "MemTotal: %lu kB", &v) == 1) {
			mem_total = v;
		} else if (sscanf(line, "MemAvailable: %lu kB", &v) == 1) {
			mem_avail = v;
			has_avail = true;
		} else if (sscanf(line, "MemFree: %lu kB", &v) == 1) {
			mem_free = v;
		} else if (sscanf(line, "Buffers: %lu kB", &v) == 1) {
			buffers = v;
		} else if (sscanf(line, "Cached: %lu kB", &v) == 1) {
			cached = v;
		}
	}
	fclose(f);
	if (mem_total == 0) {
		return false;
	}
	if (!has_avail) {
		mem_avail = mem_free + buffers + cached;
	}
	if (mem_avail > mem_total) {
		mem_avail = mem_total;
	}
	unsigned long used_kb = mem_total - mem_avail;
	*used_mb = (used_kb + 512) / 1024;
	*total_mb = (mem_total + 512) / 1024;
	*pct = (int)((used_kb * 100UL) / mem_total);
	if (*pct < 0) *pct = 0;
	if (*pct > 100) *pct = 100;
	return true;
}

static bool read_sd_usage(char *out, size_t out_sz, int *pct) {
	if (!gui_card_available() || !qp_sd_root[0]) {
		return false;
	}
	struct statvfs sv;
	if (statvfs(qp_sd_root, &sv) != 0 || sv.f_blocks == 0) {
		return false;
	}
	unsigned long long total = (unsigned long long)sv.f_blocks * (unsigned long long)sv.f_frsize;
	unsigned long long avail = (unsigned long long)sv.f_bavail * (unsigned long long)sv.f_frsize;
	if (total == 0) {
		return false;
	}
	if (avail > total) {
		avail = total;
	}
	unsigned long long used = total - avail;
	int p = (int)((used * 100ULL) / total);
	if (p < 0) p = 0;
	if (p > 100) p = 100;
	*pct = p;
	double total_gb = (double)total / (1024.0 * 1024.0 * 1024.0);
	double used_gb = (double)used / (1024.0 * 1024.0 * 1024.0);
	if (total_gb >= 1.0) {
		snprintf(out, out_sz, "%.1f / %.1f GB (%d%%)", used_gb, total_gb, p);
	} else {
		double total_mb = (double)total / (1024.0 * 1024.0);
		double used_mb = (double)used / (1024.0 * 1024.0);
		snprintf(out, out_sz, "%.0f / %.0f MB (%d%%)", used_mb, total_mb, p);
	}
	return true;
}

static lv_color_t usage_bar_color(int pct) {
	if (pct >= 88) {
		return lv_color_make(239, 68, 68);
	}
	if (pct >= 75) {
		return lv_color_make(245, 158, 11);
	}
	return theme()->accent;
}

static bool qp_airplay_playing(void) {
	if (!airplay_get_enabled()) {
		return false;
	}
	airplay_state_t ap;
	airplay_get_state(&ap);
	return ap.playing;
}

static const char *qp_tr(const char *key, const char *vi_fb, const char *en_fb) {
	const char *s = tr(key);
	if (s && strcmp(s, key) != 0) {
		return s;
	}
	const char *cur = lang_current();
	if (cur && strcasecmp(cur, "Vietnamese") == 0) {
		return vi_fb;
	}
	return en_fb;
}

static const char *active_source_name(void) {
	usbdac_state_t dac;
	usbdac_get_state(&dac);
	if (dac.active || dac.starting) {
		return tr("dac");
	}
	if (btreceiver_is_active()) {
		return tr("btreceiver_title");
	}
	if (qp_airplay_playing()) {
		return tr("airplay");
	}
	if (dlna_get_enabled() && dlna_owns_playback()) {
		return tr("dlna");
	}
	if (radio_is_active()) {
		return tr("radio");
	}
	device_state_t st;
	device_state_get(&st);
	if (st.current_file[0]) {
		if (ytmusic_cache_owns(st.current_file)) return "YouTube Music";
		if (tidalcache_owns(st.current_file)) return "TIDAL";
		if (qobuzcache_owns(st.current_file)) return "Qobuz";
		if (soundcloudcache_is_soundcloud_path(st.current_file)) return "SoundCloud";
		if (subsonicstream_owns(st.current_file) || subsonicdl_owns(st.current_file)) return "Subsonic";
		if (jellyfincache_owns(st.current_file)) return "Jellyfin";
		if (podcastcache_is_episode(st.current_file)) return tr("podcasts");
		return qp_tr("qp_source_sd", "Thẻ nhớ", "microSD");
	}
	return qp_tr("qp_source_idle", "Đang chờ", "Idle");
}

static const char *bg_pill_label_text(int idx) {
	switch (idx) {
	case QP_BG_WIFI:
		return tr("wi_fi");
	case QP_BG_BT:
		return tr("bluetooth");
	case QP_BG_NIIHUB:
		return qp_tr("qp_bg_niihub", "Nii Web", "Nii Web");
	case QP_BG_SONIXLINK:
		return tr("sonixlink");
	case QP_BG_TRANSFER:
		return tr("wifitransfer_title");
	case QP_BG_AIRPLAY:
		return tr("airplay");
	case QP_BG_DLNA:
		return tr("dlna");
	case QP_BG_BTREC:
		return tr("btreceiver_title");
	case QP_BG_HIGHGAIN:
		return qp_tr("qp_bg_high_gain", "High Gain", "High Gain");
	case QP_BG_YT_KEEPALIVE:
		return qp_tr("qp_bg_yt_keepalive", "YT Keep-Alive", "YT Keep-Alive");
	case QP_BG_OTA_AUTO:
		return tr("qp_bg_ota_auto");
	default:
		return "";
	}
}

static bool bg_pill_is_warm(int idx) {
	return idx == QP_BG_NIIHUB || idx == QP_BG_SONIXLINK || idx == QP_BG_TRANSFER || idx == QP_BG_HIGHGAIN || idx == QP_BG_YT_KEEPALIVE;
}

static void refresh_sys_card_theme(void) {
	if (!np_card) {
		return;
	}
	bool is_light = !theme_is_dark();
	lv_color_t prim = theme()->text_primary;
	lv_color_t dim = theme()->text_secondary;
	lv_color_t track = is_light ? lv_color_make(210, 218, 228) : lv_color_make(58, 66, 78);
	lv_color_t src_bg = is_light ? lv_color_make(230, 236, 244) : lv_color_make(40, 48, 60);
	if (sys_ram_title) lv_obj_set_style_text_color(sys_ram_title, dim, 0);
	if (sys_ram_val) lv_obj_set_style_text_color(sys_ram_val, prim, 0);
	if (sys_ram_bar) lv_obj_set_style_bg_color(sys_ram_bar, track, LV_PART_MAIN);
	if (sys_sd_title) lv_obj_set_style_text_color(sys_sd_title, dim, 0);
	if (sys_sd_val) lv_obj_set_style_text_color(sys_sd_val, prim, 0);
	if (sys_sd_bar) lv_obj_set_style_bg_color(sys_sd_bar, track, LV_PART_MAIN);
	if (sys_src_row) lv_obj_set_style_bg_color(sys_src_row, src_bg, 0);
	if (sys_src_tag) lv_obj_set_style_text_color(sys_src_tag, dim, 0);
	if (sys_src_val) lv_obj_set_style_text_color(sys_src_val, prim, 0);
	if (sys_opmode_row) lv_obj_set_style_bg_color(sys_opmode_row, src_bg, 0);
	if (sys_opmode_tag) lv_obj_set_style_text_color(sys_opmode_tag, dim, 0);
	if (sys_opmode_val) lv_obj_set_style_text_color(sys_opmode_val, theme()->accent, 0);
	if (sys_bg_hdr) lv_obj_set_style_text_color(sys_bg_hdr, dim, 0);
	for (int i = 0; i < QP_BG_COUNT; i++) {
		if (!sys_bg_pill[i] || !sys_bg_pill_lbl[i]) continue;
		bool warm = bg_pill_is_warm(i);
		lv_color_t pbg = warm ? (is_light ? lv_color_make(254, 243, 199) : lv_color_make(78, 52, 16))
							  : (is_light ? lv_color_make(224, 238, 252) : lv_color_make(28, 52, 78));
		lv_color_t pfg = warm ? (is_light ? lv_color_make(146, 64, 14) : lv_color_make(253, 224, 130))
							  : (is_light ? lv_color_make(29, 78, 137) : lv_color_make(147, 197, 253));
		lv_color_t pbd = warm ? lv_color_make(245, 158, 11) : theme()->accent;
		lv_obj_set_style_bg_color(sys_bg_pill[i], pbg, 0);
		lv_obj_set_style_border_color(sys_bg_pill[i], pbd, 0);
		lv_obj_set_style_text_color(sys_bg_pill_lbl[i], pfg, 0);
	}
	for (int i = 0; i < QP_EXT_MAX; i++) {
		if (!sys_ext_pill[i] || !sys_ext_pill_lbl[i]) continue;
		lv_color_t pbg = is_light ? lv_color_make(243, 232, 255) : lv_color_make(59, 30, 84);
		lv_color_t pfg = is_light ? lv_color_make(107, 33, 168) : lv_color_make(233, 213, 255);
		lv_color_t pbd = lv_color_make(168, 85, 247);
		lv_obj_set_style_bg_color(sys_ext_pill[i], pbg, 0);
		lv_obj_set_style_border_color(sys_ext_pill[i], pbd, 0);
		lv_obj_set_style_text_color(sys_ext_pill_lbl[i], pfg, 0);
	}
	if (sys_bg_none && sys_bg_none_lbl) {
		lv_obj_set_style_bg_color(sys_bg_none, is_light ? lv_color_make(220, 252, 231) : lv_color_make(20, 56, 36), 0);
		lv_obj_set_style_border_color(sys_bg_none, lv_color_make(34, 197, 94), 0);
		lv_obj_set_style_text_color(sys_bg_none_lbl, is_light ? lv_color_make(22, 101, 52) : lv_color_make(134, 239, 172), 0);
	}
	if (sys_ota_row) {
		lv_obj_set_style_bg_color(sys_ota_row, theme()->accent, 0);
		lv_obj_set_style_bg_opa(sys_ota_row, is_light ? LV_OPA_20 : LV_OPA_30, 0);
		lv_obj_set_style_border_color(sys_ota_row, theme()->accent, 0);
	}
	if (sys_ota_lbl) lv_obj_set_style_text_color(sys_ota_lbl, prim, 0);
	if (sys_ota_view_btn) lv_obj_set_style_bg_color(sys_ota_view_btn, theme()->accent, 0);
	if (sys_ota_view_lbl) lv_obj_set_style_text_color(sys_ota_view_lbl, lv_color_white(), 0);
	if (sys_ota_skip_btn) lv_obj_set_style_bg_color(sys_ota_skip_btn, track, 0);
	if (sys_ota_skip_lbl) lv_obj_set_style_text_color(sys_ota_skip_lbl, dim, 0);
}

static void refresh_sys_card(bool force) {
	if (!np_card) {
		return;
	}
	uint32_t now = lv_tick_get();
	if (force || sys_last_stats_ms == 0 || lv_tick_elaps(sys_last_stats_ms) >= 2000) {
		sys_last_stats_ms = now;
		if (sys_ram_title) lv_label_set_text(sys_ram_title, qp_tr("qp_ram", "RAM", "RAM"));
		unsigned long ram_used = 0, ram_total = 0;
		int ram_pct = 0;
		int temp_c = power_get_temp_c();
		if (read_ram_usage_mb(&ram_used, &ram_total, &ram_pct)) {
			if (sys_ram_val) {
				if (temp_c > 0) {
					lv_label_set_text_fmt(sys_ram_val, "%lu / %lu MB (%d%%) · %d°C", ram_used, ram_total, ram_pct, temp_c);
				} else {
					lv_label_set_text_fmt(sys_ram_val, "%lu / %lu MB (%d%%)", ram_used, ram_total, ram_pct);
				}
			}
			if (sys_ram_bar) {
				lv_bar_set_value(sys_ram_bar, ram_pct, LV_ANIM_OFF);
				lv_obj_set_style_bg_color(sys_ram_bar, usage_bar_color(ram_pct), LV_PART_INDICATOR);
			}
		} else {
			if (sys_ram_val) {
				if (temp_c > 0) {
					lv_label_set_text_fmt(sys_ram_val, "-- · %d°C", temp_c);
				} else {
					lv_label_set_text(sys_ram_val, "--");
				}
			}
			if (sys_ram_bar) lv_bar_set_value(sys_ram_bar, 0, LV_ANIM_OFF);
		}
		if (sys_ram_val) {
			lv_color_t tcol = theme()->text_primary;
			if (temp_c >= 56) {
				tcol = lv_color_make(239, 68, 68);
			} else if (temp_c >= 48) {
				tcol = lv_color_make(245, 158, 11);
			}
			lv_obj_set_style_text_color(sys_ram_val, tcol, 0);
		}
		if (sys_sd_title) lv_label_set_text(sys_sd_title, qp_tr("qp_storage", "Bộ nhớ", "Storage"));
		char sd_txt[64];
		int sd_pct = 0;
		if (read_sd_usage(sd_txt, sizeof(sd_txt), &sd_pct)) {
			if (sys_sd_val) lv_label_set_text(sys_sd_val, sd_txt);
			if (sys_sd_bar) {
				lv_bar_set_value(sys_sd_bar, sd_pct, LV_ANIM_OFF);
				lv_obj_set_style_bg_color(sys_sd_bar, usage_bar_color(sd_pct), LV_PART_INDICATOR);
			}
		} else {
			if (sys_sd_val) lv_label_set_text(sys_sd_val, qp_tr("qp_sd_none", "Chưa cắm thẻ", "No card"));
			if (sys_sd_bar) lv_bar_set_value(sys_sd_bar, 0, LV_ANIM_OFF);
		}
	}

	if (sys_src_tag) lv_label_set_text(sys_src_tag, qp_tr("qp_source", "Nguồn phát", "Source"));
	if (sys_src_val) scrolltext_set(sys_src_val, active_source_name());
	if (sys_opmode_tag) lv_label_set_text(sys_opmode_tag, tr("opmode_cc_label"));
	if (sys_opmode_val) scrolltext_set(sys_opmode_val, tr(opmode_name_key(opmode_get())));
	if (sys_bg_hdr) lv_label_set_text(sys_bg_hdr, qp_tr("qp_bg_running", "Chạy ngầm / Nguồn nhiệt", "Background / Heat"));
	if (sys_bg_none_lbl) lv_label_set_text(sys_bg_none_lbl, qp_tr("qp_bg_none", "Không có tiến trình nóng máy", "No active heat sources"));

	bool active[QP_BG_COUNT];
	active[QP_BG_WIFI] = wifi_get_enabled();
	active[QP_BG_BT] = bluetooth_get_enabled();
	active[QP_BG_NIIHUB] = niihub_get_enabled();
	active[QP_BG_SONIXLINK] = sonixlink_get_enabled();
	active[QP_BG_TRANSFER] = wifitransfer_get_enabled();
	active[QP_BG_AIRPLAY] = airplay_get_enabled();
	active[QP_BG_DLNA] = dlna_get_enabled();
	active[QP_BG_BTREC] = btreceiver_is_active();
	active[QP_BG_HIGHGAIN] = musicsettings_high_gain();
	active[QP_BG_YT_KEEPALIVE] = ytmusic_keepalive_get_enabled();
	active[QP_BG_OTA_AUTO] = ota_auto_enabled();

	if (sys_ota_row) {
		char ota_tag[32] = "";
		if (ota_auto_has_pending(ota_tag, sizeof(ota_tag), NULL, 0)) {
			char ota_txt[80];
			snprintf(ota_txt, sizeof(ota_txt), "%s %s", tr("ota_banner_new"), ota_tag);
			if (sys_ota_lbl) scrolltext_set(sys_ota_lbl, ota_txt);
			if (sys_ota_view_lbl) lv_label_set_text(sys_ota_view_lbl, tr("ota_banner_view"));
			lv_obj_set_hidden(sys_ota_row, false);
		} else {
			lv_obj_set_hidden(sys_ota_row, true);
		}
	}

	int count = 0;
	for (int i = 0; i < QP_BG_COUNT; i++) {
		if (sys_bg_pill[i]) {
			lv_obj_set_hidden(sys_bg_pill[i], !active[i]);
		}
		if (sys_bg_pill_lbl[i] && active[i]) {
			lv_label_set_text(sys_bg_pill_lbl[i], bg_pill_label_text(i));
		}
		if (active[i]) {
			count++;
		}
	}
	int ext_shown = 0;
	int ext_total = extplugins_count();
	for (int i = 0; i < ext_total && ext_shown < QP_EXT_MAX; i++) {
		const extplugin_entry_t *ep = extplugins_at(i);
		if (!ep || ep->state != EXTPLUGIN_LOADED) continue;
		snprintf(sys_ext_id[ext_shown], sizeof(sys_ext_id[ext_shown]), "%s", ep->id);
		if (sys_ext_pill[ext_shown]) {
			lv_obj_set_hidden(sys_ext_pill[ext_shown], false);
		}
		if (sys_ext_pill_lbl[ext_shown]) {
			char lbl_buf[80];
			snprintf(lbl_buf, sizeof(lbl_buf), "SD: %s", ep->name[0] ? ep->name : ep->id);
			lv_label_set_text(sys_ext_pill_lbl[ext_shown], lbl_buf);
		}
		ext_shown++;
		count++;
	}
	for (int k = ext_shown; k < QP_EXT_MAX; k++) {
		sys_ext_id[k][0] = '\0';
		if (sys_ext_pill[k]) {
			lv_obj_set_hidden(sys_ext_pill[k], true);
		}
	}
	if (sys_bg_none) {
		lv_obj_set_hidden(sys_bg_none, count > 0);
	}
}

static void refresh_audio_buttons(void);
static void level_follow(void);

static void poll_cb(lv_timer_t *timer) {
	(void)timer;
	refresh_sys_card(false);
	// The circles can be turned off by something other than a tap while the
	// panel is open -- line out ends when its jack is pulled or when Bluetooth
	// takes the sound -- so the row is repainted with the card.
	refresh_audio_buttons();
	// Same for the slider, when it is showing the volume: the side keys and a
	// Bluetooth remote move that level from outside this row.
	level_follow();
}

// ---------------------------------------------------------------------------
// open / close
// ---------------------------------------------------------------------------

static void anim_y_cb(void *obj, int32_t v);

// Defined further down with the circle buttons; panel_prepare() needs it here.
static void refresh_audio_buttons(void);

// Defined with the sheet build; panel_prepare() and the theme refresh need it.
static void panel_glass_frost_apply(void);

// The full-screen object behind the sheet has no background: it exists only to
// collect the tap that closes the sheet, and LVGL does not draw a background it
// cannot see.
//
// It must stay that way. A translucent veil over the whole 480x720 screen would
// have to be blended every frame of the slide, with everything under it redrawn
// first to blend against -- the whole page plus a full-screen alpha pass, at
// every step, on a CPU that is also feeding the DAC.
static void anim_y_cb(void *obj, int32_t v) { lv_obj_set_y((lv_obj_t *)obj, v); }

// True when the sheet raised the status bar itself and so has to put it away
// again. That happens exactly when the control centre is opened from the
// player, the one page that hides the bar.
static bool raised_topbar;

// Restores whatever the page underneath had. Called when the sheet has finished
// sliding away, not when it starts: the bar has to stay up for the whole slide,
// or it flickers out from under a sheet still on screen.
//
// The bar goes back down only if the player is still the thing underneath. A
// long press on one of the icons closes the player and loads a page while this
// slide is still running, and a page keeps its status bar: without the check
// the bar would be hidden on that page a fifth of a second after it appeared,
// taking the grabber under it with it.
static void restore_topbar(void) {
	if (raised_topbar) {
		raised_topbar = false;
		if (player_sheet_is_open()) {
			topbar_set_hidden(true);
		}
	}
}

static void hide_when_parked_cb(lv_anim_t *a) {
	(void)a;
	if (!panel_open) {
		lv_obj_set_hidden(veil, true);
		restore_topbar();
	}
}

static void panel_slide_to(int y, bool animate) {
	lv_anim_delete(panel, anim_y_cb); // never race a previous slide
	if (!animate) {
		lv_obj_set_y(panel, y);
		if (!panel_open) {
			lv_obj_set_hidden(veil, true);
			restore_topbar();
		}
		return;
	}
	lv_anim_t a;
	lv_anim_init(&a);
	lv_anim_set_var(&a, panel);
	lv_anim_set_exec_cb(&a, anim_y_cb);
	lv_anim_set_values(&a, lv_obj_get_y(panel), y);
	lv_anim_set_duration(&a, PANEL_ANIM_MS);
	lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
	lv_anim_set_completed_cb(&a, hide_when_parked_cb);
	lv_anim_start(&a);
}

// ---------------------------------------------------------------------------
// Turning the page (see the note over controls_card)
// ---------------------------------------------------------------------------

static void page_dots_refresh(void) {
	for (int i = 0; i < QP_PAGE_COUNT; i++) {
		if (!page_dot[i]) {
			continue;
		}
		lv_obj_set_style_bg_color(page_dot[i], theme()->text_primary, 0);
		lv_obj_set_style_bg_opa(page_dot[i], i == page_now ? LV_OPA_COVER : LV_OPA_30, 0);
		lv_obj_set_hidden(page_dot[i], i >= pages_used);
	}
}

static void page_show(int page, bool animate) {
	if (page >= pages_used) {
		page = pages_used - 1;
	}
	if (page < 0) {
		page = 0;
	}
	page_now = page;
	if (pages_view) {
		lv_obj_scroll_to_x(pages_view, page * page_w, animate ? LV_ANIM_ON : LV_ANIM_OFF);
	}
	page_dots_refresh();
}

// The finger is moving the row, or it has just settled: the dots follow the
// page that is nearer.
static void pages_scrolled_cb(lv_event_t *e) {
	(void)e;
	if (!pages_view || page_w <= 0) {
		return;
	}
	int page = (lv_obj_get_scroll_x(pages_view) + page_w / 2) / page_w;
	if (page >= pages_used) {
		page = pages_used - 1;
	}
	if (page < 0) {
		page = 0;
	}
	if (page != page_now) {
		page_now = page;
		page_dots_refresh();
	}
}

static void page_dots_clicked_cb(lv_event_t *e) {
	(void)e;
	if (press_dragged || pages_used < 2) {
		return;
	}
	page_show((page_now + 1) % pages_used, true);
}

// Puts the cards and the grabber where the arrangement in force wants them.
//
// Only the grabber moves: in the stock arrangement it is under the status bar,
// at the edge the sheet is dragged out by, and in the classic one it is at the
// foot of the sheet, which is the edge that one leaves from. The strip it lives
// in is the same height either way and the cards keep the same room, so what
// changes is which side of them it sits on -- a dozen pixels of offset, and the
// cards' top.
//
// Called when the sheet is about to open, so a change of setting is picked up at
// the next pull rather than at the next boot.
static void place_sheet(void) {
	int scheme = gestures_stock() ? 1 : 0;
	if (scheme == placed_scheme) {
		return;
	}
	placed_scheme = scheme;
	card_top = gestures_stock() ? card_top_stock : card_top_classic;
	if (controls_card) {
		lv_obj_align(controls_card, LV_ALIGN_TOP_MID, 0, card_top);
	}
	if (np_card) {
		lv_obj_set_y(np_card, card_top + card_h_base + card_gap);
	}
	if (grabber) {
		if (gestures_stock()) {
			lv_obj_align(grabber, LV_ALIGN_TOP_MID, 0, bar_clear);
		} else {
			lv_obj_align(grabber, LV_ALIGN_BOTTOM_MID, 0, 0);
		}
	}
}

// ---------------------------------------------------------------------------
// The sliders under the buttons
//
// The single-slider choice is preserved when two rails are enabled; those two
// rails take their own pair of jobs. Turning the second rail off returns to
// the exact single-rail choice.
// ---------------------------------------------------------------------------

static const char *level_target_name(quickpanel_level_target_t target) {
	if (target == QP_LEVEL_VOLUME) return "volume";
	if (target == QP_LEVEL_SOUNDFIELD) return "soundfield";
	return "brightness";
}

static quickpanel_level_target_t parse_level_target(const char *saved, quickpanel_level_target_t fallback) {
	if (saved) {
		if (strcmp(saved, "volume") == 0) return QP_LEVEL_VOLUME;
		if (strcmp(saved, "soundfield") == 0) return QP_LEVEL_SOUNDFIELD;
		if (strcmp(saved, "brightness") == 0) return QP_LEVEL_BRIGHTNESS;
	}
	return fallback;
}

quickpanel_level_target_t quickpanel_level_target(void) {
	const char *saved = config_get("quickpanel", "level_target", NULL);
	// A player updated from the two-state setting has no level_target yet:
	// its volume switch is still the answer it gave.
	return parse_level_target(saved, config_get_int("quickpanel", "volume_slider", 0) ?
							  QP_LEVEL_VOLUME : QP_LEVEL_BRIGHTNESS);
}
bool quickpanel_volume_slider(void) { return quickpanel_level_target() == QP_LEVEL_VOLUME; }
bool quickpanel_both_sliders(void) { return config_get_bool("quickpanel", "both_sliders", false); }

// The two rails are stored as their targets, not as a single pair code, so a
// player that already had both sliders on keeps its old brightness + volume
// pair when it updates. Equal or unknown targets are repaired on the way out.
quickpanel_level_pair_t quickpanel_level_pair(void) {
	quickpanel_level_target_t first = parse_level_target(config_get("quickpanel", "level_pair_first", NULL),
														QP_LEVEL_BRIGHTNESS);
	quickpanel_level_target_t second = parse_level_target(config_get("quickpanel", "level_pair_second", NULL),
														 QP_LEVEL_VOLUME);
	if (first == second) second = first == QP_LEVEL_BRIGHTNESS ? QP_LEVEL_VOLUME : QP_LEVEL_BRIGHTNESS;
	if (first == QP_LEVEL_BRIGHTNESS) {
		return second == QP_LEVEL_SOUNDFIELD ? QP_LEVEL_PAIR_BRIGHTNESS_SOUNDFIELD :
											QP_LEVEL_PAIR_BRIGHTNESS_VOLUME;
	}
	if (first == QP_LEVEL_VOLUME && second == QP_LEVEL_SOUNDFIELD) return QP_LEVEL_PAIR_VOLUME_SOUNDFIELD;
	// Volume + brightness is the same pair as brightness + volume.
	return QP_LEVEL_PAIR_BRIGHTNESS_VOLUME;
}

static void level_sync(void);

void quickpanel_set_level_pair(quickpanel_level_pair_t pair) {
	quickpanel_level_target_t first = QP_LEVEL_BRIGHTNESS;
	quickpanel_level_target_t second = QP_LEVEL_VOLUME;
	if (pair == QP_LEVEL_PAIR_BRIGHTNESS_SOUNDFIELD) {
		second = QP_LEVEL_SOUNDFIELD;
	} else if (pair == QP_LEVEL_PAIR_VOLUME_SOUNDFIELD) {
		first = QP_LEVEL_VOLUME;
		second = QP_LEVEL_SOUNDFIELD;
	}
	config_set("quickpanel", "level_pair_first", level_target_name(first));
	config_set("quickpanel", "level_pair_second", level_target_name(second));
	config_save();
	level_sync();
}

// The Soundfield rail becomes the remaining control when the plugin is off,
// rather than showing a slider that cannot change anything. Which control it
// becomes depends on the pair: brightness + Soundfield falls back to volume;
// volume + Soundfield falls back to brightness.
static void pair_targets(quickpanel_level_pair_t pair, quickpanel_level_target_t *first,
						 quickpanel_level_target_t *second) {
	bool soundfield = addons_enabled("soundfield");
	quickpanel_level_target_t a = QP_LEVEL_BRIGHTNESS;
	quickpanel_level_target_t b = QP_LEVEL_VOLUME;
	if (pair == QP_LEVEL_PAIR_BRIGHTNESS_SOUNDFIELD) {
		b = soundfield ? QP_LEVEL_SOUNDFIELD : QP_LEVEL_VOLUME;
	} else if (pair == QP_LEVEL_PAIR_VOLUME_SOUNDFIELD) {
		a = QP_LEVEL_VOLUME;
		b = soundfield ? QP_LEVEL_SOUNDFIELD : QP_LEVEL_BRIGHTNESS;
	}
	if (first) *first = a;
	if (second) *second = b;
}

// Which job each visible rail is doing right now. The single-rail choice is
// untouched by the pair, so turning the second rail off comes back to it; a
// Soundfield single rail falls back to brightness when its plugin is off.
static quickpanel_level_target_t level_mode(void) {
	if (level_both) {
		quickpanel_level_target_t first;
		pair_targets(quickpanel_level_pair(), &first, NULL);
		return first;
	}
	quickpanel_level_target_t target = quickpanel_level_target();
	if (target == QP_LEVEL_SOUNDFIELD && !addons_enabled("soundfield")) return QP_LEVEL_BRIGHTNESS;
	return target;
}

static quickpanel_level_target_t level_mode_second(void) {
	quickpanel_level_target_t second;
	pair_targets(quickpanel_level_pair(), NULL, &second);
	return second;
}

static quickpanel_level_target_t level_target_for_slider(lv_obj_t *slider) {
	return slider == volume_slider ? level_mode_second() : level_mode();
}

// Keep the rails independent, including the volume warning colour and the
// Soundfield glyph on the width rail.
static void level_icon_refresh_one(lv_obj_t *icon_obj, lv_obj_t *slider, quickpanel_level_target_t target) {
	if (!icon_obj || !slider) return;
	const lv_image_dsc_t *icon = &icon_sun;
	lv_color_t fill = theme()->accent;
	if (target == QP_LEVEL_VOLUME) {
		int percent = get_volume_percent();
		icon = percent <= 0 ? &icon_volume_mute :
			percent < VOLUME_WARN_PERCENT ? &icon_volume_low : &icon_volume_high;
		if (percent > VOLUME_WARN_PERCENT) fill = VOLUME_WARN_COLOR;
	} else if (target == QP_LEVEL_SOUNDFIELD) {
		icon = &icon_soundfield_quick;
	}
	lv_image_set_src(icon_obj, icon);
	// With two rails the sun sits directly above another glyph, so its visible
	// rays need the same inset as the speaker art: the sun starts 1 px into its
	// 30 px source, the speaker 3 px. Nudge it down one drawn pixel, and leave
	// it alone on a single rail where there is nothing to line up with.
	int32_t offset_x = 0;
	int32_t offset_y = 0;
	if (qp_compact && level_both && icon == &icon_sun) {
		offset_y = 1;
	}
	lv_image_set_offset_x(icon_obj, offset_x);
	lv_image_set_offset_y(icon_obj, offset_y);
	lv_obj_set_style_bg_color(slider, fill, LV_PART_INDICATOR);
}

static void level_icon_refresh(void) {
	level_icon_refresh_one(level_icon, level_slider, level_mode());
	if (level_both) level_icon_refresh_one(volume_icon, volume_slider, level_mode_second());
}

static void level_sync_one(lv_obj_t *slider, quickpanel_level_target_t target) {
	if (!slider) return;
	if (target == QP_LEVEL_VOLUME) {
		lv_slider_set_range(slider, 0, 100);
		if (!lv_obj_has_state(slider, LV_STATE_PRESSED))
			lv_slider_set_value(slider, get_volume_percent(), LV_ANIM_OFF);
	} else if (target == QP_LEVEL_SOUNDFIELD) {
		// The full page works in hundredths with a 0.05 step; the rail has
		// one notch per step, so 0..40 covers mono through twice natural.
		int steps = (SOUNDFIELD_WIDTH_MAX - SOUNDFIELD_WIDTH_MIN) / SOUNDFIELD_WIDTH_STEP;
		lv_slider_set_range(slider, 0, steps);
		if (!lv_obj_has_state(slider, LV_STATE_PRESSED)) {
			int width = soundfield_get_width();
			if (width < SOUNDFIELD_WIDTH_MIN || width > SOUNDFIELD_WIDTH_MAX) width = SOUNDFIELD_WIDTH_DEFAULT;
			lv_slider_set_value(slider, (width - SOUNDFIELD_WIDTH_MIN) / SOUNDFIELD_WIDTH_STEP, LV_ANIM_OFF);
		}
	} else {
		long max = power_get_max_brightness();
		if (max <= 0) max = 100;
		long floor = power_get_min_brightness();
		lv_slider_set_range(slider, (int32_t)floor, (int32_t)max);
		if (!lv_obj_has_state(slider, LV_STATE_PRESSED)) {
			long value = power_get_brightness();
			if (value < floor) value = max;
			lv_slider_set_value(slider, (int32_t)value, LV_ANIM_OFF);
		}
	}
	theme_apply_slider_knob(slider);
	lv_obj_set_style_bg_color(slider, theme()->text_secondary, LV_PART_MAIN);
}

static void level_sync(void) {
	if (!level_slider) return;
	level_both = quickpanel_both_sliders();
	quickpanel_level_target_t target = level_mode();
	level_is_volume = target == QP_LEVEL_VOLUME;
	level_sync_one(level_slider, target);
	if (level_both) level_sync_one(volume_slider, level_mode_second());
	level_icon_refresh();
}

// The side keys, a remote or the Soundfield page can move a value this rail
// shows without going through its slider. Which rail that is now depends on
// the chosen pair, so ask both rather than assuming the second is volume.
static void level_follow_one(lv_obj_t *slider, quickpanel_level_target_t target) {
	if (!slider || lv_obj_has_state(slider, LV_STATE_PRESSED)) return;
	if (target == QP_LEVEL_VOLUME) {
		int percent = get_volume_percent();
		if (lv_slider_get_value(slider) != percent) {
			lv_slider_set_value(slider, percent, LV_ANIM_OFF);
			level_icon_refresh();
		}
	} else if (target == QP_LEVEL_SOUNDFIELD) {
		int width = soundfield_get_width();
		int steps = (width - SOUNDFIELD_WIDTH_MIN) / SOUNDFIELD_WIDTH_STEP;
		if (lv_slider_get_value(slider) != steps) {
			lv_slider_set_value(slider, steps, LV_ANIM_OFF);
			level_icon_refresh();
		}
	}
}

static void level_follow(void) {
	level_follow_one(level_slider, level_mode());
	if (level_both) level_follow_one(volume_slider, level_mode_second());
}

static void level_layout(void);

void quickpanel_set_level_target(quickpanel_level_target_t target) {
	const char *name = "brightness";
	if (target == QP_LEVEL_VOLUME) name = "volume";
	if (target == QP_LEVEL_SOUNDFIELD) name = "soundfield";
	config_set("quickpanel", "level_target", name);
	// Keep the old switch in step: firmware that predates the three-way
	// choice, and config readers that still ask it, see the same answer.
	config_set_int("quickpanel", "volume_slider", target == QP_LEVEL_VOLUME ? 1 : 0);
	config_save();
	level_sync();
}

void quickpanel_set_volume_slider(bool on) {
	quickpanel_set_level_target(on ? QP_LEVEL_VOLUME : QP_LEVEL_BRIGHTNESS);
}

void quickpanel_set_both_sliders(bool on) {
	config_set_bool("quickpanel", "both_sliders", on);
	config_save();
	level_both = on;
	level_layout();
	level_sync();
}

// Everything the sheet has to freshen before it becomes visible, whether it is
// being animated in or dragged in a pixel at a time.
static void panel_prepare(void) {
	level_sync();

	refresh_sys_card(true);
	refresh_audio_buttons();

	place_sheet();
	panel_glass_frost_apply();

	// The sheet always comes in on its first page, as Android's does, and never
	// in edit mode.
	edit_set(false);
	page_show(0, false);

	lv_obj_set_hidden(veil, false);
	lv_obj_move_foreground(veil);

	// The player hides the status bar so artwork can run to the top edge. The
	// control centre needs it back: the clock, battery and volume belong with
	// these controls, and the sheet covers the artwork anyway while it is up.
	if (topbar_is_hidden()) {
		raised_topbar = true;
		topbar_set_hidden(false);
	}

	// The bar is also restacked above the sheet, so clock, battery and volume
	// stay readable with the control centre open.
	topbar_bring_to_front();
}

// A USB DAC and a Bluetooth receiver are both still useful places for the
// Control Centre: the transport card becomes the mode's status instead, and EQ,
// PEQ, gain, output and level controls remain live -- the receiver's audio goes
// through the same equaliser a decoded track does (btreceiver.c), which is what
// makes reaching it from here worth anything. What would take the user off the
// receiver's page asks first (see open_page()), and Bluetooth and airplane mode,
// which would end the stream, say so instead. A Wi-Fi file server still owns the
// screen, so the sheet stays shut for that.
bool quickpanel_blocked(void) {
	// The session holds the screen until its listener and card handles close.
	return wifitransfer_get_enabled();
}

void quickpanel_open(void) {
	if (!panel || panel_open || quickpanel_blocked()) {
		return;
	}
	panel_open = true;
	panel_prepare();
	// From wherever the sheet waits in the arrangement in force now: the setting
	// may have been switched since it was last put away.
	lv_obj_set_y(panel, parked_y());
	lv_timer_resume(poll_timer);
	panel_slide_to(0, true);
}

void quickpanel_close(void) {
	if (!panel || !panel_open) {
		return;
	}
	panel_open = false;
	lv_timer_pause(poll_timer);
	panel_slide_to(parked_y(), true);
}

// ---------------------------------------------------------------------------
// Following the finger: the gesture moves the sheet directly, and only the last
// stretch after the release is animated.
// ---------------------------------------------------------------------------

void quickpanel_drag_begin(void) {
	if (!panel || drag_active) {
		return;
	}
	lv_anim_delete(panel, anim_y_cb);
	drag_active = true;
	drag_from_y = panel_open ? 0 : parked_y();
	drag_begin_ms = lv_tick_get();

	if (!panel_open) {
		panel_prepare();
		lv_obj_move_foreground(panel);
		lv_obj_set_y(panel, drag_from_y);
		lv_timer_resume(poll_timer); // the card is visible from the first pixel of travel
	}
}

void quickpanel_drag_update(int dy) {
	if (!drag_active) {
		return;
	}
	// Between parked and up, whichever side of the screen the sheet is parked on.
	int parked = parked_y();
	int y = drag_from_y + dy;
	if (parked > 0 ? y > parked : y < parked) {
		y = parked;
	}
	if (parked > 0 ? y < 0 : y > 0) {
		y = 0;
	}
	lv_obj_set_y(panel, y);
}

void quickpanel_drag_end(void) {
	if (!drag_active) {
		return;
	}
	drag_active = false;

	// A fixed stretch of travel decides the outcome, in whichever direction the
	// gesture started: the same point-of-no-return feel as the swipe-back.
	//
	// Which way is "in" depends on the side the sheet waits on: pulled up from the
	// bottom edge it is a negative dy that brings it in, pulled down from the
	// status bar a positive one. open_dir is the dy that opens it; `towards` is
	// the travel measured towards whichever end this gesture is heading for, so
	// the same number of pixels decides both directions.
	int parked = parked_y();
	int open_dir = parked > 0 ? -1 : 1;
	int y = lv_obj_get_y(panel);
	int travel = y - drag_from_y;
	int commit = gestures_stock() ? bp_pick(DRAG_COMMIT_V1, DRAG_COMMIT_PX) : DRAG_COMMIT_PX;
	bool opening = drag_from_y != 0;
	int towards = travel * open_dir * (opening ? 1 : -1);
	bool open = opening ? towards > commit : towards <= commit;

	// Unless it was a flick, which is over long before it has covered that much.
	// Then only the direction counts.
	uint32_t elapsed = lv_tick_elaps(drag_begin_ms);
	int distance = travel > 0 ? travel : -travel;
	if (elapsed > 0 && distance >= FLICK_MIN_PX && (distance * 1000) / (int)elapsed >= FLICK_SPEED_PX_S) {
		open = opening ? towards > 0 : towards <= 0;
	}

	panel_open = open;
	if (open) {
		lv_timer_resume(poll_timer);
	} else {
		lv_timer_pause(poll_timer);
	}
	panel_slide_to(open ? 0 : parked, true);
}

static void veil_clicked_cb(lv_event_t *e) {
	(void)e;
	quickpanel_close();
}

// The way out, which is a drag towards the edge the sheet came from: upwards in
// the classic arrangement, downwards in the stock one. Either way it follows the
// finger and stays wherever it is let go of.
//
// Only a drag that is more vertical than horizontal counts. The controls card is
// a row of pages that is swiped sideways, and a thumb that starts a swipe on a
// button always drifts a little up or down on the way; that drift must not take
// the whole sheet with it. The row itself is scrolled by LVGL, which claims the
// press once it has travelled sideways far enough.
static bool qp_is_descendant(lv_obj_t *obj, lv_obj_t *ancestor) {
	if (!obj || !ancestor) {
		return false;
	}
	for (lv_obj_t *cur = obj; cur; cur = lv_obj_get_parent(cur)) {
		if (cur == ancestor) {
			return true;
		}
	}
	return false;
}

static void panel_drag_cb(lv_event_t *e) {
	static lv_point_t start;
	static bool tracking;
	static bool started_in_np;
	static enum { DRAG_NONE, DRAG_SHEET } engaged;

	lv_indev_t *indev = lv_indev_active();
	if (!indev) {
		return;
	}
	lv_event_code_t code = lv_event_get_code(e);

	if (quickpanel_blocked()) {
		return;
	}

	if (code == LV_EVENT_PRESSED) {
		lv_indev_get_point(indev, &start);
		tracking = panel_open;
		started_in_np = np_card && qp_is_descendant(lv_event_get_target(e), np_card);
		engaged = DRAG_NONE;
		press_dragged = false;
		return;
	}
	if (!tracking) {
		return;
	}

	lv_point_t p;
	lv_indev_get_point(indev, &p);
	int dy = p.y - start.y;

	if (code == LV_EVENT_PRESSING) {
		if (engaged == DRAG_NONE) {
			if (lv_indev_get_scroll_obj(indev)) {
				return; // the finger is already turning the page
			}
			if (started_in_np && np_card) {
				if ((dy < 0 && lv_obj_get_scroll_bottom(np_card) > 0) ||
					(dy > 0 && lv_obj_get_scroll_top(np_card) > 0)) {
					return; // let LVGL scroll the system status card instead
				}
			}
			int adx = p.x - start.x;
			if (adx < 0) {
				adx = -adx;
			}
			int close_dir = gestures_stock() ? 1 : -1; // the dy that puts the sheet away
			if (dy * close_dir < 8 || dy * close_dir <= adx) {
				return; // not a drag yet, or one the wrong way, or a sideways swipe
			}
			engaged = DRAG_SHEET;
			press_dragged = true;
			quickpanel_drag_begin();
		}
		quickpanel_drag_update(dy);
		return;
	}

	if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
		tracking = false;
		if (engaged == DRAG_SHEET) {
			quickpanel_drag_end();
		} else {
			// A flick quick enough to be over between two reads of the touch
			// panel produces a press and a release with no PRESSING in between,
			// so nothing was followed and the sheet stayed up -- which from the
			// outside is a control centre that sometimes ignores a quick swipe.
			// The gesture did happen: the finger went down on the sheet and came
			// up this far from where it landed.
			bool np_can_scroll = started_in_np && np_card &&
								 (lv_obj_get_scroll_top(np_card) > 0 || lv_obj_get_scroll_bottom(np_card) > 0);
			int close_dir = gestures_stock() ? 1 : -1; // the dy that puts it away
			int dx = p.x - start.x;
			int adx = dx < 0 ? -dx : dx;
			if (!np_can_scroll && code == LV_EVENT_RELEASED && dy * close_dir >= QP_EDGE_FLICK_PX && dy * close_dir > adx) {
				quickpanel_close();
			}
		}
		started_in_np = false;
		engaged = DRAG_NONE;
	}
}

// ---------------------------------------------------------------------------
// The way in, in the stock arrangement: a pull up from the bottom edge
//
// The stock firmware's gesture, and the place the status bar used to hold: the
// control centre comes up from the foot of the screen. With the classic
// arrangement chosen instead this never arms, and the status bar carries the
// pull (see topbar.c).
//
// It is watched at the input device rather than owned by a strip along the
// bottom, because such a strip would be an object of the interface sitting over
// the last few pixels of every page and taking the taps that land there -- a
// list's last row, the player's transport, a key of the keyboard. The device
// sees every press whatever is under the finger. While its direction is
// undecided, the pressed object cannot scroll itself or its ancestors. A tap or
// a different swipe is handed back; an upward pull belongs to the sheet alone.
//
// Two rules keep it out of the way. The press has to land within QP_EDGE_H of
// the bottom edge, and it has to land on the PAGE: the top layer carries the
// interface's chrome -- the status bar, the two sheets, a confirmation's veil,
// the power menu, the notice card -- and a swipe upwards while a question is on
// the screen is somebody answering it, not somebody reaching for the brightness.
// ---------------------------------------------------------------------------

static lv_indev_t *edge_indev;
static lv_point_t edge_start;
static bool edge_armed;   // the press landed in the band: watch what it does
static bool edge_engaged; // the pull has been handed to the sheet
static lv_timer_t *edge_timer;
static edge_lock_t edge_lock;

static bool edge_may_open(void) {
	// One sheet at a time, and never over a page that owns the device.
	return panel && !panel_open && !quickpanel_blocked() && !coverflow_is_open();
}

// True when the press landed on a page rather than on the chrome above it.
static bool edge_on_page(lv_obj_t *obj) {
	if (!obj) {
		return true; // nothing under the finger: a page's own background
	}
	for (lv_obj_t *o = obj; o; o = lv_obj_get_parent(o)) {
		if (o == player_screen && player_sheet_is_open()) {
			return true; // allow pulling Control Centre up over the player
		}
		if (o == lv_layer_top()) {
			return false;
		}
	}
	return true;
}

static void edge_poll_cb(lv_timer_t *timer) {
	(void)timer;
	if (!edge_armed || !edge_indev) {
		return;
	}
	lv_point_t p;
	lv_indev_get_point(edge_indev, &p);
	int dy = p.y - edge_start.y;
	int dx = p.x - edge_start.x;

	// Once claimed, LVGL waits for release instead of dispatching this press to
	// the page. The timer still sees the last point and the actual release.
	if (edge_engaged && lv_indev_get_state(edge_indev) == LV_INDEV_STATE_RELEASED) {
		edge_armed = false;
		edge_engaged = false;
		lv_timer_pause(edge_timer);
		edge_lock_release(&edge_lock);
		quickpanel_drag_update(dy);
		quickpanel_drag_end();
		return;
	}
	if (!edge_engaged) {
		int adx = dx < 0 ? -dx : dx;
		if (dy > -QP_EDGE_COMMIT_PX || -dy <= adx) {
			// Clearly not the upward edge gesture: give scrolling back without
			// waiting for release. Small movements remain eligible for a pull.
			if (adx >= QP_EDGE_COMMIT_PX || dy >= QP_EDGE_COMMIT_PX) {
				edge_armed = false;
				lv_timer_pause(edge_timer);
				edge_lock_release(&edge_lock);
			}
			return;
		}
		edge_engaged = true;
		lv_indev_wait_release(edge_indev);
		quickpanel_drag_begin();
	}
	quickpanel_drag_update(dy);
}

static void edge_indev_cb(lv_event_t *e) {
	lv_indev_t *indev = lv_indev_active();
	if (!indev || lv_indev_get_type(indev) != LV_INDEV_TYPE_POINTER) {
		return;
	}

	lv_event_code_t code = lv_event_get_code(e);
	lv_point_t p;
	lv_indev_get_point(indev, &p);

	if (code == LV_EVENT_PRESSED) {
		edge_indev = indev;
		edge_start = p;
		edge_engaged = false;
		// Only in the stock arrangement: in the classic one this edge belongs to
		// Cover Flow (see coverflow.c), and the control centre comes from the
		// status bar.
		edge_armed = gestures_stock() && edge_may_open() && p.y >= panel_h - QP_EDGE_H &&
					 edge_on_page((lv_obj_t *)lv_event_get_param(e));
		if (edge_armed) {
			edge_lock_acquire(&edge_lock, (lv_obj_t *)lv_event_get_param(e));
			lv_timer_resume(edge_timer);
		}
		return;
	}

	if (!edge_armed) {
		return;
	}
	if (code != LV_EVENT_RELEASED && code != LV_EVENT_INDEV_RESET) {
		return;
	}

	edge_armed = false;
	lv_timer_pause(edge_timer);
	edge_lock_release(&edge_lock);

	if (edge_engaged) {
		edge_engaged = false;
		// The last travel the timer saw is up to one poll old; the release is
		// where the finger actually stopped.
		if (code == LV_EVENT_RELEASED) {
			quickpanel_drag_update(p.y - edge_start.y);
		}
		quickpanel_drag_end();
		return;
	}

	// A flick quick enough to be over between two reads of the panel: nothing
	// was followed, but the finger did go up from the bottom edge, so the sheet
	// comes up the way it would have anyway.
	int dy = p.y - edge_start.y;
	int dx = p.x - edge_start.x;
	int adx = dx < 0 ? -dx : dx;
	if (code == LV_EVENT_RELEASED && dy <= -QP_EDGE_FLICK_PX && -dy > adx) {
		// This release belongs to the flick, not to a button underneath it.
		lv_indev_reset(indev, NULL);
		quickpanel_open();
	}
}

// ---------------------------------------------------------------------------
// controls
// ---------------------------------------------------------------------------

// The row's one slider, in whichever of its three jobs it is doing. The panel
// follows the finger either way; what changes is what it is turning up.
static void level_changed_cb(lv_event_t *e) {
	lv_obj_t *slider = lv_event_get_target(e);
	quickpanel_level_target_t target = level_target_for_slider(slider);
	if (target == QP_LEVEL_VOLUME) {
		set_volume_percent((int)lv_slider_get_value(slider));
		int percent = get_volume_percent();
		if (lv_slider_get_value(slider) != percent) lv_slider_set_value(slider, percent, LV_ANIM_OFF);
		level_icon_refresh();
		topbar_refresh_volume(percent);
	} else if (target == QP_LEVEL_SOUNDFIELD) {
		int width = SOUNDFIELD_WIDTH_MIN + (int)lv_slider_get_value(slider) * SOUNDFIELD_WIDTH_STEP;
		soundfield_set_width(width);
		// Moving this rail is a request to hear the change: switch the module
		// on the first time it is used. Its own setter saves the width already.
		if (!soundfield_get_enabled()) soundfield_set_enabled(true);
		level_icon_refresh();
	} else {
		power_set_brightness(lv_slider_get_value(slider));
	}
}

static void level_released_cb(lv_event_t *e) {
	lv_obj_t *slider = lv_event_get_target(e);
	quickpanel_level_target_t target = level_target_for_slider(slider);
	if (target == QP_LEVEL_VOLUME) {
		volume_profile_persist();
	} else if (target == QP_LEVEL_BRIGHTNESS) {
		config_set_int("screen", "brightness", (int)lv_slider_get_value(slider));
		config_save();
	}
	// Soundfield's setter saved its width on every step of the drag.
}

// ---------------------------------------------------------------------------
// the order of the round buttons
// ---------------------------------------------------------------------------

// What an empty place in the grid is written as.
#define QP_SLOT_EMPTY_KEY "-"

// A list is written as keys of at most eight names each -- `order` and
// `order_more`, `hidden`, `hidden_more`, `hidden_more2` and `hidden_more3` --
// because a setting holds 127 characters and sixteen names do not fit in them.
// Eight of the longest do, with room to spare. The grid needs two keys, and the
// buttons left out of it as many as there are buttons: four cover thirty-two.
#define QP_LIST_SPLIT 8
#define QP_ORDER_KEYS 3
#define QP_HIDDEN_KEYS 4

static const char *const order_key_name[QP_ORDER_KEYS] = {"order", "order_more", "order_more2"};
static const char *const hidden_key_name[QP_HIDDEN_KEYS] = {"hidden", "hidden_more", "hidden_more2", "hidden_more3"};

// Reads one comma-separated list of button names into `out`, keeping only names
// that are still buttons and dropping the ones already taken by an earlier
// list. A truncated or hand-mangled setting therefore costs the names it
// mangled and nothing else. "-" is kept as an empty place, which is how the
// grid's gaps survive a restart.
static uint8_t parse_list(const char *saved, uint8_t *out, uint8_t cap, bool *placed) {
	uint8_t n = 0;
	const char *p = saved ? saved : "";

	while (*p && n < cap) {
		while (*p == ',' || *p == ' ') {
			p++;
		}
		const char *start = p;
		while (*p && *p != ',') {
			p++;
		}
		size_t len = (size_t)(p - start);
		while (len > 0 && start[len - 1] == ' ') {
			len--;
		}
		if (len == strlen(QP_SLOT_EMPTY_KEY) && strncmp(QP_SLOT_EMPTY_KEY, start, len) == 0) {
			out[n++] = QP_BTN_NONE;
			continue;
		}
		for (int i = 0; i < QP_BTN_COUNT && len; i++) {
			if (placed[i] || strlen(button_key[i]) != len || strncmp(button_key[i], start, len) != 0) {
				continue;
			}
			placed[i] = true;
			out[n++] = (uint8_t)i;
			break;
		}
	}
	return n;
}

// The layout the config file is written in.
//
//   1  no grid and no list of the ones left out; every button was in the panel
//   2  a visible list and a hidden list, crossfade out and SonixLink in its place
//   3  a grid of eight places that can be empty
//   4  a grid of sixteen places, written without the empty ones at its end and
//      split over two keys each (see QP_LIST_SPLIT)
//
// A file older than the current version is brought forward on the way in: at 1
// crossfade leaves the panel and SonixLink takes the place it had, and below 4
// the list is poured into the first eight places, anything past the eighth
// going out with the rest. The other eight start empty: the panel a file of
// that age describes is the panel it keeps.
//
// Nothing is written here. The move is worked out again at every start until
// the page is used, and then saved with the rest -- a boot that changes nothing
// has no business writing to the card.
//   5  a grid of eighteen places (six pages of three labeled buttons), split
//      over three keys (order, order_more, order_more2)
#define QP_LAYOUT_VERSION 5

static void order_load(void) {
	if (order_loaded) {
		return;
	}
	order_loaded = true;

	long saved_version = config_get_int("quickpanel", "layout", 1);
	int grid = saved_version < 4 ? 8 : QP_SLOT_COUNT;

	bool placed[QP_BTN_COUNT] = {false};

	bool pristine = !config_get("quickpanel", "layout", NULL) && !config_get("quickpanel", "order", NULL) &&
					!config_get("quickpanel", "order_more", NULL) && !config_get("quickpanel", "order_more2", NULL) &&
					!config_get("quickpanel", "hidden", NULL) && !config_get("quickpanel", "hidden_more", NULL);

	// Long enough for a saved grid of empty places plus every button the file
	// never mentioned, which is the worst a hand-edited file can produce.
	uint8_t line[QP_SLOT_COUNT + QP_BTN_COUNT];
	uint8_t line_n = parse_list(config_get("quickpanel", order_key_name[0], ""), line, QP_LIST_SPLIT, placed);
	if (saved_version >= 4) {
		for (int k = 1; k < QP_ORDER_KEYS; k++) {
			if (k == 2 && saved_version < 5) {
				break;
			}
			line_n += parse_list(config_get("quickpanel", order_key_name[k], ""), line + line_n,
								 (uint8_t)(QP_SLOT_COUNT - line_n), placed);
		}
	}
	hidden_n = 0;
	for (int k = 0; k < QP_HIDDEN_KEYS; k++) {
		hidden_n += parse_list(config_get("quickpanel", hidden_key_name[k], ""), hidden + hidden_n,
							   (uint8_t)(QP_BTN_COUNT - hidden_n), placed);
	}

	// Anything the file did not mention: a fresh install, or a button that did
	// not exist when it was written. It goes into the panel, because a control
	// nobody has decided about is better offered than hidden -- except the two
	// below, and the grid is already full without them.
	for (int i = 0; i < QP_BTN_COUNT; i++) {
		if (placed[i]) {
			continue;
		}
		// Crossfade, which the migration below is taking out on purpose, and the
		// buttons that arrive into a panel already holding eight: DLNA, the three
		// sleep timers, Wi-Fi transfer and gapless. The PEQ profile switch also
		// appends without moving an existing button, but takes an empty place
		// only when the grid has one. A full grid leaves it in Settings, where
		// the user can make room; an upgrade never rearranges chosen controls.
		//
		// The second page's toggles wait as well, for the same reason: a saved
		// panel is somebody's arrangement, and ten new buttons are not to be
		// poured into its empty places unasked.
		bool waits = i == QP_BTN_DLNA || i == QP_BTN_SLEEP_MUSIC || i == QP_BTN_SLEEP_AUDIOBOOK ||
					 i == QP_BTN_SLEEP_PODCAST || i == QP_BTN_WIFI_TRANSFER || i == QP_BTN_GAPLESS ||
					 i >= QP_BTN_AIRPLANE;
		if ((saved_version < 2 && i == QP_BTN_FADE) || waits) {
			hidden[hidden_n++] = (uint8_t)i;
		} else {
			line[line_n++] = (uint8_t)i;
		}
	}

	if (saved_version < 2) {
		// Crossfade out, SonixLink into the place it held. By name and not by
		// index, because the saved order is the user's and not the built-in one.
		for (int i = 0; i < line_n; i++) {
			if (line[i] != QP_BTN_FADE) {
				continue;
			}
			line[i] = QP_BTN_SONIXLINK;
			hidden[hidden_n++] = QP_BTN_FADE;

			// SonixLink was appended a moment ago as an unmentioned button; now
			// that it has a place of its own, that copy has to go.
			for (int j = i + 1; j < line_n; j++) {
				if (line[j] == QP_BTN_SONIXLINK) {
					memmove(&line[j], &line[j + 1], (size_t)(line_n - j - 1));
					line_n--;
					break;
				}
			}
			break;
		}
	}

	if (pristine) {
		// The panel as it ships: the first page is the eight buttons it has
		// always opened with, in the order it always had them, and the second
		// holds the parametric equaliser and the toggles of the second page.
		// Everything else waits in Settings.
		static const uint8_t shipped[] = {
			QP_BTN_WIFI,		QP_BTN_BLUETOOTH,	QP_BTN_SONIXLINK,
			QP_BTN_EQ,			QP_BTN_MSEB,		QP_BTN_GAIN,
			QP_BTN_LINEOUT,		QP_BTN_PEQ,			QP_BTN_AIRPLAY,
			QP_BTN_DLNA,		QP_BTN_WIFI_TRANSFER, QP_BTN_FADE,
			QP_BTN_CROSSFEED,	QP_BTN_REPLAYGAIN,	QP_BTN_MONO,
			QP_BTN_KEYLOCK,		QP_BTN_SCREEN_OFF,	QP_BTN_POWER,
		};
		const int shipped_n = (int)(sizeof(shipped) / sizeof(shipped[0]));
		bool taken[QP_BTN_COUNT] = {false};
		line_n = 0;
		hidden_n = 0;
		for (int i = 0; i < shipped_n && i < QP_SLOT_COUNT; i++) {
			line[line_n++] = shipped[i];
			taken[shipped[i]] = true;
		}
		for (int i = 0; i < QP_BTN_COUNT; i++) {
			if (!taken[i]) {
				hidden[hidden_n++] = (uint8_t)i;
			}
		}
		saved_version = QP_LAYOUT_VERSION;
		grid = shipped_n;
	}

	// Into the grid. From version 3 on the list already carries the empty
	// places as QP_BTN_NONE, so this is a copy; below it, it is the pour.
	int at = 0;
	for (int i = 0; i < line_n && at < grid; i++) {
		slots[at++] = line[i];
	}
	while (at < QP_SLOT_COUNT) {
		slots[at++] = QP_BTN_NONE;
	}

	// Whatever did not fit, which only the buttons appended above can be.
	for (int i = grid; i < line_n; i++) {
		if (line[i] < QP_BTN_COUNT) {
			hidden[hidden_n++] = line[i];
		}
	}
}

// Writes `count` names from `items` under `key`, "-" for an empty place.
static void write_list(const char *key, const uint8_t *items, int count) {
	char text[QP_LIST_SPLIT * 20];
	size_t used = 0;

	text[0] = '\0';
	for (int i = 0; i < count; i++) {
		const char *name = items[i] < QP_BTN_COUNT ? button_key[items[i]] : QP_SLOT_EMPTY_KEY;
		int wrote = snprintf(text + used, sizeof(text) - used, "%s%s", i ? "," : "", name);
		if (wrote <= 0 || (size_t)wrote >= sizeof(text) - used) {
			break;
		}
		used += (size_t)wrote;
	}
	config_set("quickpanel", key, text);
}

static void order_save(void) {
	// Up to the last button: the empty places after it are what a short list
	// reads back as anyway.
	int last = QP_SLOT_COUNT;
	while (last > 0 && slots[last - 1] >= QP_BTN_COUNT) {
		last--;
	}
	for (int k = 0, from = 0; k < QP_ORDER_KEYS; k++, from += QP_LIST_SPLIT) {
		int n = last - from;
		n = n < 0 ? 0 : n > QP_LIST_SPLIT ? QP_LIST_SPLIT : n;
		write_list(order_key_name[k], slots + from, n);
	}

	for (int k = 0, from = 0; k < QP_HIDDEN_KEYS; k++, from += QP_LIST_SPLIT) {
		int n = hidden_n - from;
		n = n < 0 ? 0 : n > QP_LIST_SPLIT ? QP_LIST_SPLIT : n;
		write_list(hidden_key_name[k], hidden + from, n);
	}

	config_set_int("quickpanel", "layout", QP_LAYOUT_VERSION);
	config_save();
}

static lv_obj_t *button_widget(quickpanel_button_t which) {
	switch (which) {
	case QP_BTN_WIFI:
		return wifi_btn;
	case QP_BTN_BLUETOOTH:
		return bt_btn;
	case QP_BTN_AIRPLAY:
		return airplay_btn;
	case QP_BTN_MSEB:
		return mseb_btn;
	case QP_BTN_EQ:
		return eq_btn;
	case QP_BTN_FADE:
		return fade_btn;
	case QP_BTN_GAIN:
		return gain_btn;
	case QP_BTN_LINEOUT:
		return lineout_btn;
	case QP_BTN_SONIXLINK:
		return sonixlink_btn;
	case QP_BTN_PEQ:
		return peq_btn;
	case QP_BTN_PEQ_PROFILE:
		return peq_profile_btn;
	case QP_BTN_DLNA:
		return dlna_btn;
	case QP_BTN_SLEEP_MUSIC:
		return sleep_music_btn;
	case QP_BTN_SLEEP_AUDIOBOOK:
		return sleep_audiobook_btn;
	case QP_BTN_SLEEP_PODCAST:
		return sleep_podcast_btn;
	case QP_BTN_WIFI_TRANSFER:
		return wifi_transfer_btn;
	case QP_BTN_GAPLESS:
		return gapless_btn;
	case QP_BTN_AIRPLANE:
		return airplane_btn;
	case QP_BTN_CROSSFEED:
		return crossfeed_btn;
	case QP_BTN_SOUNDFIELD:
		return soundfield_btn;
	case QP_BTN_REPLAYGAIN:
		return replaygain_btn;
	case QP_BTN_MONO:
		return mono_btn;
	case QP_BTN_KEYLOCK:
		return keylock_btn;
	case QP_BTN_LED:
		return led_btn;
	case QP_BTN_ROTATE:
		return rotate_btn;
	case QP_BTN_SCREEN_OFF:
		return screen_off_btn;
	case QP_BTN_POWER:
		return power_btn;
	default:
		return NULL;
	}
}

static lv_obj_t *tile_widget(quickpanel_button_t which) {
	if (which < 0 || which >= QP_BTN_COUNT) {
		return NULL;
	}
	return tile_box[which] ? tile_box[which] : button_widget(which);
}

// Whether the button has anything to switch. A module that is off in Plugins
// has no button, whatever the layout says: the layout keeps its place for it
// and the panel closes up round the gap.
static bool button_available(quickpanel_button_t which) {
	switch (which) {
	case QP_BTN_MSEB:
		return addons_enabled("mseb");
	case QP_BTN_EQ:
		return addons_enabled("eq");
	case QP_BTN_PEQ:
	case QP_BTN_PEQ_PROFILE:
		return addons_enabled("peq");
	case QP_BTN_CROSSFEED:
		return addons_enabled("crossfeed");
	case QP_BTN_SOUNDFIELD:
		return addons_enabled("soundfield");
	case QP_BTN_MONO:
		return addons_enabled("mono");
	default:
		return true;
	}
}

// Edit mode's look: a ring round every tile, and a heavier, fully opaque one
// round the tile that has been picked up. A ring and not a movement, so nothing
// shifts under a finger; and on every tile, because that is what says the panel
// is not a row of switches at the moment.
static void edit_style_refresh(void) {
	for (int b = 0; b < QP_BTN_COUNT; b++) {
		lv_obj_t *w = button_widget((quickpanel_button_t)b);
		if (!w) {
			continue;
		}
		bool sel = edit_mode && b == edit_sel;
		int thin = qp_compact ? 1 : 2;
		lv_obj_set_style_outline_width(w, !edit_mode ? 0 : sel ? thin + 2 : thin, 0);
		lv_obj_set_style_outline_pad(w, 1, 0);
		lv_obj_set_style_outline_color(w, theme()->accent, 0);
		lv_obj_set_style_outline_opa(w, sel ? LV_OPA_COVER : LV_OPA_40, 0);
	}
}

// Puts the widgets in the grid's order: QP_SLOT_VISIBLE to a page, page by page.
// Every page is a wrapping flex, so a child's index is its position on screen and
// nothing has to be rebuilt; a hidden child is skipped by the flex layout, so an
// empty place in the grid is simply a button the panel does not draw, and the
// page closes up behind it. A button whose module is switched off in Plugins has
// no place either, and the buttons after it move up into the room it leaves.
static void order_apply(void) {
	int at = 0;
	int on_page[QP_PAGE_COUNT] = {0};
	for (int i = 0; i < QP_SLOT_COUNT; i++) {
		if (slots[i] >= QP_BTN_COUNT) {
			continue;
		}
		lv_obj_t *tile = tile_widget((quickpanel_button_t)slots[i]);
		if (!tile) {
			continue;
		}
		if (!button_available((quickpanel_button_t)slots[i])) {
			lv_obj_set_hidden(tile, true);
			continue;
		}
		int page = at / QP_SLOT_VISIBLE;
		lv_obj_t *home = page_row[page];
		if (lv_obj_get_parent(tile) != home) {
			lv_obj_set_parent(tile, home);
		}
		lv_obj_set_hidden(tile, false);
		lv_obj_move_to_index(tile, on_page[page]++);
		at++;
	}
	for (int i = 0; i < hidden_n; i++) {
		lv_obj_t *tile = tile_widget((quickpanel_button_t)hidden[i]);
		if (tile) {
			lv_obj_set_hidden(tile, true);
		}
	}

	pages_used = at > QP_SLOT_VISIBLE ? (at + QP_SLOT_VISIBLE - 1) / QP_SLOT_VISIBLE : 1;
	if (pages_used > QP_PAGE_COUNT) {
		pages_used = QP_PAGE_COUNT;
	}

	// With more than one page the card takes dots_room from the now-playing card
	// for the dots, which has height to spare under its transport; with one page
	// both stay as they always were.
	if (controls_card) {
		level_layout();
		lv_obj_set_hidden(page_dots, pages_used < 2);
		// A single page has nothing to slide to; a stray sideways drag on it
		// must not shift the buttons off-centre.
		lv_obj_set_scrollable(pages_view, pages_used >= 2);
	}
	page_show(page_now, false);
	edit_style_refresh();
}

int quickpanel_hidden_count(void) {
	order_load();
	return hidden_n;
}

quickpanel_button_t quickpanel_hidden_at(int position) {
	order_load();
	if (position < 0 || position >= hidden_n) {
		return QP_BTN_NONE;
	}
	return (quickpanel_button_t)hidden[position];
}

// Takes `button` out of the list of the ones left out. A handful of bytes, so a
// memmove and not a data structure.
static void hidden_remove(quickpanel_button_t button) {
	for (int i = 0; i < hidden_n; i++) {
		if (hidden[i] != button) {
			continue;
		}
		memmove(&hidden[i], &hidden[i + 1], (size_t)(hidden_n - i - 1));
		hidden_n--;
		return;
	}
}

static void layout_changed(void) {
	order_save();
	order_apply();
}

int quickpanel_in_use_count(void) {
	order_load();
	int n = 0;
	for (int i = 0; i < QP_SLOT_COUNT; i++) {
		n += slots[i] < QP_BTN_COUNT;
	}
	return n;
}

quickpanel_button_t quickpanel_in_use_at(int position) {
	order_load();
	for (int i = 0; i < QP_SLOT_COUNT; i++) {
		if (slots[i] < QP_BTN_COUNT && position-- == 0) {
			return (quickpanel_button_t)slots[i];
		}
	}
	return QP_BTN_NONE;
}

// The buttons in the panel without `button`, in order and with no gaps.
static int in_use_without(quickpanel_button_t button, uint8_t *out) {
	int n = 0;
	for (int i = 0; i < QP_SLOT_COUNT; i++) {
		if (slots[i] < QP_BTN_COUNT && slots[i] != button) {
			out[n++] = slots[i];
		}
	}
	return n;
}

static void hidden_insert(quickpanel_button_t button, int position) {
	if (position < 0) {
		position = 0;
	}
	if (position > hidden_n) {
		position = hidden_n;
	}
	memmove(&hidden[position + 1], &hidden[position], (size_t)(hidden_n - position));
	hidden[position] = (uint8_t)button;
	hidden_n++;
}

void quickpanel_move_in_use(quickpanel_button_t button, int position) {
	order_load();
	if (button < 0 || button >= QP_BTN_COUNT) {
		return;
	}
	uint8_t list[QP_SLOT_COUNT + 1];
	int n = in_use_without(button, list);
	hidden_remove(button);

	if (position < 0) {
		position = 0;
	}
	if (position > n) {
		position = n;
	}
	memmove(&list[position + 1], &list[position], (size_t)(n - position));
	list[position] = (uint8_t)button;
	n++;

	// One too many: the last goes to the top of the ones left out.
	if (n > QP_SLOT_COUNT) {
		hidden_insert((quickpanel_button_t)list[--n], 0);
	}
	for (int i = 0; i < QP_SLOT_COUNT; i++) {
		slots[i] = i < n ? list[i] : QP_BTN_NONE;
	}
	layout_changed();
}

void quickpanel_move_hidden(quickpanel_button_t button, int position) {
	order_load();
	if (button < 0 || button >= QP_BTN_COUNT) {
		return;
	}
	uint8_t list[QP_SLOT_COUNT];
	int n = in_use_without(button, list);
	for (int i = 0; i < QP_SLOT_COUNT; i++) {
		slots[i] = i < n ? list[i] : QP_BTN_NONE;
	}
	hidden_remove(button);
	hidden_insert(button, position);
	layout_changed();
}

// ---------------------------------------------------------------------------
// Edit mode
//
// Settings > More > Control centre is the place to choose *which* buttons the
// panel carries; this is the quick way to say *where*. A long press on the card
// where there is no button -- the margins, the gaps between the buttons, the
// dots -- puts the tiles in edit mode: each one gets a ring, and the slider's
// row turns into a Done button. A tap picks a tile up; a tap on another tile
// swaps the two, wherever they are, so a tile can cross to the other page by
// trading places with one there. A second tap on the picked-up tile puts it
// down again, and so does a tap on nothing. Every swap is saved at once, the
// same way the settings page saves its moves.
//
// Taps and not a drag: a tile cannot be carried across a page that is itself
// swiped, with one thumb, on a 240 px card -- and a swap needs no drop target
// to aim for. The pages are still turned by a swipe or by the dots while
// editing, which is why a transparent sheet lies over them: it takes the taps
// off the buttons without a line of change to their own handlers, and turns the
// swipe into a page itself.
//
// The sheet never comes in edit mode: panel_prepare() always starts without it.
// ---------------------------------------------------------------------------

static quickpanel_button_t edit_tile_at(const lv_point_t *p) {
	if (!page_row[page_now]) {
		return QP_BTN_NONE;
	}
	for (uint32_t i = 0; i < lv_obj_get_child_count(page_row[page_now]); i++) {
		lv_obj_t *child = lv_obj_get_child(page_row[page_now], (int32_t)i);
		if (lv_obj_is_hidden(child)) {
			continue;
		}
		lv_area_t a;
		lv_obj_get_coords(child, &a);
		if (p->x < a.x1 || p->x > a.x2 || p->y < a.y1 || p->y > a.y2) {
			continue;
		}
		for (int b = 0; b < QP_BTN_COUNT; b++) {
			if (tile_widget((quickpanel_button_t)b) == child) {
				return (quickpanel_button_t)b;
			}
		}
	}
	return QP_BTN_NONE;
}

// A tap while editing: `tile` is what it landed on, or QP_BTN_NONE.
static void edit_tap(quickpanel_button_t tile) {
	order_load();
	if ((int)tile >= QP_BTN_COUNT || (int)tile == edit_sel) {
		// Nothing, or the tile already picked up: put it down.
		edit_sel = QP_BTN_NONE;
		edit_style_refresh();
		return;
	}
	if (edit_sel >= QP_BTN_COUNT) {
		edit_sel = tile;
		edit_style_refresh();
		return;
	}
	int a = -1, b = -1;
	for (int i = 0; i < QP_SLOT_COUNT; i++) {
		a = slots[i] == edit_sel ? i : a;
		b = slots[i] == tile ? i : b;
	}
	edit_sel = QP_BTN_NONE;
	if (a < 0 || b < 0) {
		edit_style_refresh();
		return;
	}
	uint8_t held = slots[a];
	slots[a] = slots[b];
	slots[b] = held;
	layout_changed();
}

// The sheet over the pages: a tap is a tap on a tile, a sideways swipe turns
// the page, and a vertical one belongs to the sheet and is left to bubble to it.
static void edit_overlay_cb(lv_event_t *e) {
	static lv_point_t start;
	lv_indev_t *indev = lv_indev_active();
	if (!indev) {
		return;
	}
	lv_event_code_t code = lv_event_get_code(e);
	lv_point_t p;
	lv_indev_get_point(indev, &p);
	if (code == LV_EVENT_PRESSED) {
		start = p;
		return;
	}
	if (code != LV_EVENT_RELEASED || press_dragged) {
		return;
	}
	int dx = p.x - start.x;
	int dy = p.y - start.y;
	int adx = dx < 0 ? -dx : dx;
	int ady = dy < 0 ? -dy : dy;
	if (adx >= 30 && adx > ady) {
		page_show(page_now + (dx < 0 ? 1 : -1), true);
		return;
	}
	if (adx > 12 || ady > 12) {
		return; // a drag that was not a swipe, and not a tap either
	}
	edit_tap(edit_tile_at(&p));
}

static void edit_done_cb(lv_event_t *e) {
	(void)e;
	edit_set(false);
}

static void edit_set(bool on) {
	if (on == edit_mode) {
		return;
	}
	edit_mode = on;
	edit_sel = QP_BTN_NONE;
	if (controls_card && edit_done && level_row && pages_view) {
		if (on) {
			lv_obj_update_layout(controls_card);
			edit_overlay = lv_obj_create(controls_card);
			lv_obj_set_ignore_layout(edit_overlay, true);
			lv_obj_set_pos(edit_overlay, lv_obj_get_x(pages_view), lv_obj_get_y(pages_view));
			lv_obj_set_size(edit_overlay, lv_obj_get_width(pages_view), lv_obj_get_height(pages_view));
			lv_obj_set_style_bg_opa(edit_overlay, LV_OPA_TRANSP, 0);
			lv_obj_set_style_border_width(edit_overlay, 0, 0);
			lv_obj_set_style_shadow_width(edit_overlay, 0, 0);
			lv_obj_set_style_radius(edit_overlay, 0, 0);
			lv_obj_set_style_pad_all(edit_overlay, 0, 0);
			lv_obj_set_scrollable(edit_overlay, false);
			lv_obj_set_event_bubble(edit_overlay, true);
			lv_obj_add_event_cb(edit_overlay, edit_overlay_cb, LV_EVENT_PRESSED, NULL);
			lv_obj_add_event_cb(edit_overlay, edit_overlay_cb, LV_EVENT_RELEASED, NULL);
			// The colours follow the theme in force now, not the one at startup.
			lv_obj_set_style_bg_color(edit_done, theme()->accent, 0);
			lv_obj_set_style_text_color(lv_obj_get_child(edit_done, 0), theme_on_accent(), 0);
		} else if (edit_overlay) {
			lv_obj_delete(edit_overlay);
			edit_overlay = NULL;
		}
		lv_obj_set_hidden(level_row, on);
		if (volume_row) lv_obj_set_hidden(volume_row, on || !level_both);
		lv_obj_set_hidden(edit_done, !on);
	}
	edit_style_refresh();
}

// The long press that starts it: on the card itself, the pages, a page's empty
// ground or the dots -- not on a button, whose long press opens its page.
static void edit_enter_cb(lv_event_t *e) {
	if (edit_mode || press_dragged || quickpanel_blocked()) {
		return;
	}
	lv_obj_t *t = lv_event_get_target_obj(e);
	bool ground = t == controls_card || t == pages_view || t == page_dots;
	for (int i = 0; i < QP_PAGE_COUNT; i++) {
		ground = ground || t == page_row[i];
	}
	if (ground) {
		edit_set(true);
	}
}

const char *quickpanel_button_tag(quickpanel_button_t button) {
	if (button < 0 || button >= QP_BTN_COUNT) {
		return "";
	}
	return button_tag[button];
}

const lv_image_dsc_t *quickpanel_button_icon(quickpanel_button_t button) {
	switch (button) {
	case QP_BTN_WIFI:
		return &icon_wifi;
	case QP_BTN_BLUETOOTH:
		return &icon_bluetooth;
	case QP_BTN_AIRPLAY:
		return &icon_airplay_quick;
	case QP_BTN_MSEB:
		return &icon_mseb;
	case QP_BTN_EQ:
		return &icon_equalizer;
	case QP_BTN_FADE:
		return &icon_fade_track;
	case QP_BTN_GAIN:
		return &icon_low_gain;
	case QP_BTN_LINEOUT:
		return &icon_lineout;
	case QP_BTN_SONIXLINK:
		return &icon_sonixlink_quick;
	case QP_BTN_PEQ:
	case QP_BTN_PEQ_PROFILE:
		return &icon_peq_quick;
	case QP_BTN_DLNA:
		return &icon_dlna_quick;
	case QP_BTN_SLEEP_MUSIC:
		return &icon_sleep_music_quick;
	case QP_BTN_SLEEP_AUDIOBOOK:
		return &icon_sleep_audiobook_quick;
	case QP_BTN_SLEEP_PODCAST:
		return &icon_sleep_podcast_quick;
	case QP_BTN_WIFI_TRANSFER:
		return &icon_wifi_transfer_quick;
	case QP_BTN_GAPLESS:
		return &icon_gapless_on_quick;
	case QP_BTN_AIRPLANE:
		return &icon_airplane_quick;
	case QP_BTN_CROSSFEED:
		return &icon_crossfeed_quick;
	case QP_BTN_SOUNDFIELD:
		return &icon_soundfield_quick;
	case QP_BTN_REPLAYGAIN:
		return &icon_replaygain_quick;
	case QP_BTN_MONO:
		return &icon_mono_quick;
	case QP_BTN_KEYLOCK:
		return &icon_keylock_quick;
	case QP_BTN_LED:
		return &icon_led_quick;
	case QP_BTN_ROTATE:
		return &icon_rotate_quick;
	case QP_BTN_SCREEN_OFF:
		return &icon_screen_off_quick;
	case QP_BTN_POWER:
		return &icon_power_menu_quick;
	default:
		return &icon_wifi;
	}
}

// ---------------------------------------------------------------------------
// construction
// ---------------------------------------------------------------------------

// First in line for a circle's tap and hold: a press that has become a drag of
// the sheet or the card ends there, and the circle's own handlers never hear of
// it. The finger stays on a circle while the sheet carries both, and a circle
// keeps its press while the finger leaves it, so either would otherwise end the
// drag by toggling or by opening a page.
static void circle_guard_cb(lv_event_t *e) {
	if (press_dragged) {
		lv_event_stop_processing(e);
	}
}

// One round quick control: a circle in the pressed-surface colour with the
// glyph centred on it. Callers attach their own handlers. Presses bubble on to
// the sheet, so a drag that starts on a circle moves the sheet or the card like
// a drag anywhere else.
static void place_peq_profile_icon(lv_obj_t *icon) {
	// The quick glyphs are 46 px built-ins; SD art arrives at its own
	// resolution, so the drawn size is fixed and the scale is derived.
	theme_icon_fit_scale(icon, lv_image_get_src(icon), qp_v3 ? 24 : (qp_compact ? 20 : 34));
	// This image is used above a profile number. Center its scaled artwork in
	// the upper part of the circle; a top-edge alignment plus a positive offset
	// pushed the chart glyph down toward the lower rim, especially on V1.
	lv_obj_align(icon, LV_ALIGN_CENTER, 0, -circle_button_size / 5);
}

static lv_obj_t *make_circle_button(lv_obj_t *parent, const lv_image_dsc_t *glyph) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_set_event_bubble(btn, true);
	lv_obj_add_event_cb(btn, circle_guard_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(btn, circle_guard_cb, LV_EVENT_LONG_PRESSED, NULL);
	lv_obj_set_size(btn, circle_button_size, circle_button_size);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
	// The neutral circle that follows the theme; its border too is the shared
	// style's -- none, except OLED's ring around an idle circle.
	lv_obj_add_style(btn, &theme_style_switch, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);

	lv_obj_t *icon = lv_image_create(btn);
	lv_image_set_src(icon, glyph);
	lv_obj_add_style(icon, &theme_style_icon, 0);
	lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
	if (qp_compact) {
		theme_icon_fit_scale(icon, glyph, qp_v3 ? 28 : 22);
	}
	lv_obj_center(icon);

	return btn;
}

// Wraps a round quick button inside a labeled tile with a single-line centered
// label underneath that auto-scrolls horizontally in a loop when too long.
static lv_obj_t *make_quick_tile(lv_obj_t *parent, quickpanel_button_t id, const lv_image_dsc_t *glyph) {
	lv_obj_t *tile = lv_obj_create(parent);
	lv_obj_set_size(tile, qp_tile_w, qp_tile_h);
	lv_obj_set_style_bg_opa(tile, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(tile, 0, 0);
	lv_obj_set_style_shadow_width(tile, 0, 0);
	lv_obj_set_style_pad_all(tile, 0, 0);
	lv_obj_set_style_pad_gap(tile, 4, 0);
	lv_obj_set_scrollable(tile, false);
	lv_obj_set_clickable(tile, false);
	lv_obj_set_event_bubble(tile, true);
	lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *btn = make_circle_button(tile, glyph);

	const lv_font_t *lf = qp_compact ? &font_ui_14 : &font_ui_16;
	lv_obj_t *lbl = lv_label_create(tile);
	lv_obj_set_width(lbl, qp_tile_w);
	lv_obj_set_height(lbl, qp_tile_label_h);
	lv_obj_set_style_text_font(lbl, lf, 0);
	lv_obj_set_style_text_color(lbl, theme()->text_primary, 0);
	lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
	scrolltext_apply(lbl);
	scrolltext_set(lbl, tr(button_tag[id]));

	tile_box[id] = tile;
	tile_lbl[id] = lbl;
	return btn;
}

// Paints a quick button for its state: accent fill with a white glyph while on
// (black on a white accent), the neutral circle while off.
static void circle_button_set_on(lv_obj_t *btn, bool on) {
	if (!btn) {
		return;
	}
	lv_obj_t *icon = lv_obj_get_child(btn, 0);

	if (on) {
		lv_obj_set_style_bg_color(btn, theme()->accent, 0);
		lv_obj_set_style_bg_opa(btn, theme_is_liquid_glass() ? THEME_GLASS_ACCENT_OPA : LV_OPA_COVER, 0);
		lv_obj_set_style_border_width(btn, 0, 0); // a filled circle needs no ring
		if (icon) {
			lv_obj_set_style_image_recolor(icon, theme_on_accent(), 0);
		}
	} else {
		lv_obj_remove_local_style_prop(btn, LV_STYLE_BG_COLOR, 0);
		lv_obj_remove_local_style_prop(btn, LV_STYLE_BG_OPA, 0);
		lv_obj_remove_local_style_prop(btn, LV_STYLE_BORDER_WIDTH, 0);
		if (icon) {
			lv_obj_remove_local_style_prop(icon, LV_STYLE_IMAGE_RECOLOR, 0);
		}
	}
}

// Whether that timer will actually stop the music: the switch on AND a length
// chosen. See the note over the handlers.
static bool sleep_timer_armed(sleeptimer_kind_t kind);

// Whether airplane mode is in force. See the note over its handler.
static bool airplane_active(void);

// Repaints every round control from the state it switches, so the panel shows
// the truth even when the setting was changed somewhere else.
static void refresh_audio_buttons(void) {
	circle_button_set_on(eq_btn, eq_get_enabled());
	circle_button_set_on(mseb_btn, mseb_get_enabled());
	circle_button_set_on(wifi_btn, wifi_get_enabled());
	circle_button_set_on(bt_btn, bluetooth_get_enabled());
	circle_button_set_on(fade_btn, musicsettings_fade_enabled());
	circle_button_set_on(airplay_btn, airplay_get_enabled());
	circle_button_set_on(sonixlink_btn, sonixlink_get_enabled());
	circle_button_set_on(dlna_btn, dlna_get_enabled());
	circle_button_set_on(peq_btn, peq_get_enabled());
	circle_button_set_on(peq_profile_btn, peq_get_enabled());
	if (peq_profile_btn) {
		lv_obj_t *number = lv_obj_get_child(peq_profile_btn, 1);
		lv_label_set_text_fmt(number, "%d", peq_get_profile());
		lv_obj_set_style_text_color(number, peq_get_enabled() ? theme_on_accent() : theme()->text_primary, 0);
	}
	circle_button_set_on(sleep_music_btn, sleep_timer_armed(SLEEPTIMER_MUSIC));
	circle_button_set_on(sleep_audiobook_btn, sleep_timer_armed(SLEEPTIMER_AUDIOBOOK));
	circle_button_set_on(sleep_podcast_btn, sleep_timer_armed(SLEEPTIMER_PODCAST));
	circle_button_set_on(wifi_transfer_btn, wifitransfer_get_enabled());

	int gain_lvl = musicsettings_gain_level();
	int gain_levels = alsa_gain_level_count();
	const lv_image_dsc_t *gain_icon = &icon_low_gain;
	if (gain_levels == 3) {
		gain_icon = gain_lvl == 0 ? &icon_low_gain : (gain_lvl == 1 ? &icon_mid_gain : &icon_high_gain);
	} else if (gain_lvl > 0) {
		gain_icon = &icon_high_gain;
	}
	if (gain_btn) {
		lv_obj_t *icon = lv_obj_get_child(gain_btn, 0);
		if (icon) {
			lv_image_set_src(icon, gain_icon);
			if (qp_compact) {
				theme_icon_fit_scale(icon, gain_icon, qp_v3 ? 28 : 22);
			}
		}
	}
	circle_button_set_on(gain_btn, gain_lvl > 0);
	circle_button_set_on(lineout_btn, lineout_is_active());

	// The drawing changes with the state as well as the fill: the two halves
	// closed up while on, apart while off.
	bool gapless = musicsettings_gapless_enabled();
	if (gapless_btn) {
		lv_obj_t *icon = lv_obj_get_child(gapless_btn, 0);
		if (icon) {
			lv_image_set_src(icon, gapless ? &icon_gapless_on_quick : &icon_gapless_off_quick);
		}
	}
	circle_button_set_on(gapless_btn, gapless);

	// The second page.
	circle_button_set_on(airplane_btn, airplane_active());
	circle_button_set_on(crossfeed_btn, crossfeed_get_enabled());
	circle_button_set_on(soundfield_btn, soundfield_get_enabled());
	circle_button_set_on(replaygain_btn, replaygain_mode() != REPLAYGAIN_OFF);
	circle_button_set_on(mono_btn, mono_get_enabled());
	circle_button_set_on(keylock_btn, config_get_bool("power", "lock_keys_screen_off", false));
	circle_button_set_on(led_btn, config_get_bool("power", "led_on", true) &&
									 !config_get_bool("power", "led_stealth", false));
	circle_button_set_on(rotate_btn, display_get_rotated());
	// Screen off and the power menu are not switches: they are never lit.

	lv_color_t lbl_col = theme()->text_primary;
	for (int b = 0; b < QP_BTN_COUNT; b++) {
		if (!tile_lbl[b]) {
			continue;
		}
		lv_obj_set_style_text_color(tile_lbl[b], lbl_col, 0);
		scrolltext_set(tile_lbl[b], tr(button_tag[b]));
	}
}

// After a button has switched something: the circles repaint, and the page
// under the sheet is told, since it may be the very page that setting lives on
// and must not go on showing the old state. Pages that carry one of these
// settings answer LV_EVENT_REFRESH by reading it again; the rest ignore it.
static void toggled(void) {
	refresh_audio_buttons();
	lv_obj_t *page = lv_screen_active();
	if (page) {
		lv_obj_send_event(page, LV_EVENT_REFRESH, NULL);
	}
}

// Line out: the jack driven for an amplifier, at the fixed level the stock
// player uses. Switching it on is worth a word first -- the output goes to full
// scale, and a pair of headphones still in the socket would say so loudly --
// while switching it off needs none, since it only ever lowers the level back
// to the user's own.
// The level moves the instant the mode is switched, so the number in the status
// bar has to move with it. Left to the bar's own poll, the figure would lag the
// sound by up to a second.
static void lineout_applied(void) {
	refresh_audio_buttons();
	topbar_refresh_volume(get_volume_percent());
}

static void lineout_confirmed(void *user) {
	(void)user;
	lineout_set(true);
	lineout_applied();
}

static void lineout_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}

	if (lineout_is_active()) {
		lineout_set(false);
		lineout_applied();
		return;
	}

	// Bluetooth has no analogue jack to drive. Do not block on jack detection:
	// some V1 firmware reports the same switch state with the 3.5 mm plug in
	// and out. The confirmation below warns that Line Out forces the level to
	// 100; the audio layer uses the V1's analogue 3.5 mm route when detection is
	// unavailable.
	if (bluetooth_audio_active()) {
		gui_notify_popup("quickpanel_line_out_needs_the_jack");
		return;
	}

	quickpanel_close(); // the dialog belongs to the page, not under the sheet
	confirm_show("quickpanel_line_out", tr("quickpanel_the_volume_will_go_to_100"), "quickpanel_activate", lineout_confirmed, NULL);
}

// ---------------------------------------------------------------------------
// The receiver, and what the control centre may do to it
//
// The sheet opens over the receiver's page, and almost everything on it is
// harmless there. Three kinds of thing are not.
//
// The equaliser's pages -- EQ, MSEB and PEQ -- are the reason the sheet is
// allowed here at all: the receiver's audio goes through them (btreceiver.c),
// so they are where the sound it is playing is set. With the page's switch off,
// opening one of them would end the mode in the middle of the song, so the
// receiver is held for it and waits behind it (btreceiversession.h). Back out
// of the equaliser and it is where it was. With the switch on, every page is
// one the receiver can wait behind.
//
// When reception is tied to the page, every other page asks the question the
// page's own back button asks and goes on once the answer is yes. With nothing
// playing there is nothing to ask: a page waiting for a phone to connect is
// simply left. A background session just carries on.
//
// The two switches that would take the radio away from under the stream --
// Bluetooth, and airplane mode -- are not offered at all while it lasts; they
// say why. Hold the receiver's card to stop it before switching them.
// ---------------------------------------------------------------------------

// The user is in the receiver: it is playing, its page is open waiting for a
// sender, it is parked behind one of the equaliser's pages, or it is running in
// the background.
static bool receiver_session(void) { return btreceiver_is_active() || btreceiversession_in_use(); }

// The pages the receiver can wait behind: the ones that set what its audio goes
// through. Not the others that sit beside them in the sheet -- crossfeed and
// soundfield are applied to a decoded track and not to a received stream, so a
// page for them would be a page of settings that do nothing here.
static bool page_serves_receiver(lv_obj_t *screen) {
	return screen && (screen == peqpage_screen() || screen == musicsettings_eq_screen() ||
					  screen == musicsettings_mseb_screen());
}

typedef void (*after_receiver_t)(void *user);
static after_receiver_t after_receiver_fn;
static void *after_receiver_user;

static void after_receiver_run(void *unused) {
	(void)unused;
	after_receiver_t fn = after_receiver_fn;
	void *user = after_receiver_user;
	after_receiver_fn = NULL;
	after_receiver_user = NULL;
	if (fn) {
		fn(user);
	}
}

static void after_receiver_declined(void *unused) {
	(void)unused;
	after_receiver_fn = NULL;
	after_receiver_user = NULL;
}

static void receiver_leave_confirmed(void *unused) {
	(void)unused;
	btreceiversession_end();
	// One turn of the event loop later, as the receiver page's own leave does
	// it: this runs from inside the confirmation's handler, and a screen change
	// made from under a dialog that is still closing is lost.
	lv_async_call(after_receiver_run, NULL);
}

// Leaves the receiver on the way to somewhere it would otherwise have to stop,
// then runs `then`. A background session is not going to stop, so nothing is
// asked. Otherwise, while it is playing that is a question first, and `then`
// waits for the yes -- and is dropped on a no. With nothing playing the session
// is ended quietly and `then` runs at once.
static void leave_receiver_then(after_receiver_t then, void *user) {
	if (btreceiversession_background()) {
		then(user);
		return;
	}
	if (!btreceiver_is_active()) {
		btreceiversession_end();
		then(user);
		return;
	}
	after_receiver_fn = then;
	after_receiver_user = user;
	quickpanel_close(); // the dialog belongs to the page, not under the sheet
	confirm_show_with_cancel("btreceiver_leave_confirm", "btreceiver_leave_confirm_note", "leave",
							 receiver_leave_confirmed, NULL, NULL, after_receiver_declined, NULL);
}

static void wifi_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (!wifi_available()) {
		return; // no radio to switch; the settings page explains why
	}
	if (!wifi_get_enabled() && !opmode_allows_wifi()) {
		gui_notify_popup("opmode_wifi_blocked");
		return;
	}
	wifi_set_enabled(!wifi_get_enabled());
	toggled();
	topbar_refresh_radios();
}

static void bt_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (!bluetooth_available()) {
		return;
	}
	if (!bluetooth_get_enabled() && !opmode_allows_bluetooth()) {
		gui_notify_popup("opmode_bt_blocked");
		return;
	}
	if (receiver_session()) {
		btreceiversession_end();
	}
	bluetooth_set_enabled(!bluetooth_get_enabled());
	toggled();
	topbar_refresh_radios();
}

// Whether there is a network to be reachable on. The same question the pages of
// these three services ask, so the circle and the page never disagree.
static bool wifi_is_connected(void) {
	wifi_status_t status;
	wifi_get_status(&status);
	return status.state == WIFI_STATE_CONNECTED && status.ip[0] != '\0';
}

// Switching one of the network services on with no network. Says so and
// refuses, rather than lighting a circle for something nothing can reach.
//
// Switching OFF is never gated: if it is on it goes off, whatever has happened
// to the network meanwhile.
static bool network_needed(const char *why) {
	if (wifi_is_connected()) {
		return false;
	}
	gui_notify_popup(why);
	return true;
}

// The AirPlay circle switches the receiver on: from then on the player is
// merely discoverable by phones. It does not stop playback, prompt, or open
// anything. Local music stops only when a phone actually starts sending audio,
// and it is the receiving thread that stops it (play_worker in
// system/airplay.c), not this tap. Reachable is not the same as in use, and
// this matches the Wi-Fi and Bluetooth circles beside it, which also switch on
// without switching anything off.
static void airplay_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}

	bool want = !airplay_get_enabled();

	if (want) {
		if (!opmode_allows_wifi() || !opmode_allows_net_daemons()) {
			gui_notify_popup("opmode_wifi_blocked");
			return;
		}
		if (!airplay_available()) {
			gui_notify_popup("airplay_unavailable");
			return;
		}
		if (network_needed("quickpanel_airplay_only_works_over_wi_fi")) {
			return;
		}
	}

	airplay_set_enabled(want);
	toggled();
}

static void mseb_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return; // the long press that opened the page must not also toggle
	}
	musicsettings_set_mseb_enabled(!mseb_get_enabled());
	toggled();
}

static void eq_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	musicsettings_set_eq_enabled(!eq_get_enabled());
	toggled();
}

static void fade_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	musicsettings_set_fade_enabled(!musicsettings_fade_enabled());
	toggled();
}

// SonixLink, same contract as the radios: a tap switches the server on or off,
// a hold opens its page, which is where the address and the port are. And the
// same gate as AirPlay beside it -- a server with no network to listen on is a
// lit circle that means nothing.
static void sonixlink_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}

	bool want = !sonixlink_get_enabled();
	if (want && (!opmode_allows_wifi() || !opmode_allows_net_daemons())) {
		gui_notify_popup("opmode_wifi_blocked");
		return;
	}
	// Bluetooth carries it too, for a paired phone: Wi-Fi is needed only when
	// Bluetooth is off.
	if (want && !bluetooth_get_enabled() && network_needed("sonixlink_needs_wifi_or_bluetooth")) {
		return;
	}

	sonixlink_set_enabled(want);
	toggled();
}

// ---------------------------------------------------------------------------
// The sleep timers
//
// Three switches for three timers, and what they are for is the switching OFF:
// "it is later than I thought, do not stop" is a thing somebody thinks with the
// player already in their hand, without wanting to walk into the settings page
// of whichever of the three is counting.
//
// Lit means it will actually stop the music, which is the switch AND a length:
// the switch on with the wheels at 00:00 arms nothing (see sleeptimer.h), and a
// button lit for that would be a button that lies. Pressing one with no length
// chosen says so rather than lighting up and doing nothing.
// ---------------------------------------------------------------------------

static bool sleep_timer_armed(sleeptimer_kind_t kind) {
	return sleeptimer_enabled(kind) && sleeptimer_minutes(kind) > 0;
}

static void sleep_timer_clicked(sleeptimer_kind_t kind) {
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}

	if (sleeptimer_enabled(kind)) {
		sleeptimer_set_enabled(kind, false);
	} else if (sleeptimer_minutes(kind) > 0) {
		sleeptimer_set_enabled(kind, true);
	} else {
		gui_notify_popup("quickpanel_sleep_no_length");
		return;
	}
	toggled();
}

static void sleep_music_clicked_cb(lv_event_t *e) {
	(void)e;
	sleep_timer_clicked(SLEEPTIMER_MUSIC);
}

static void sleep_audiobook_clicked_cb(lv_event_t *e) {
	(void)e;
	sleep_timer_clicked(SLEEPTIMER_AUDIOBOOK);
}

static void sleep_podcast_clicked_cb(lv_event_t *e) {
	(void)e;
	sleep_timer_clicked(SLEEPTIMER_PODCAST);
}

static void open_page(lv_obj_t *screen);

// A hold opens the page that sets the length: the playback options for music,
// the audiobook options, the podcast settings. Looked up at the press rather
// than when the buttons are made, since not every one of those pages exists
// by then.
static void sleep_page_cb(lv_event_t *e) {
	sleeptimer_kind_t kind = (sleeptimer_kind_t)(intptr_t)lv_event_get_user_data(e);
	lv_obj_t *screen = kind == SLEEPTIMER_MUSIC		 ? musicsettings_playback_screen()
					   : kind == SLEEPTIMER_AUDIOBOOK ? audiobooksettings_screen
													  : podcastpage_settings_screen();
	open_page(screen);
}

// DLNA, the third of the same family: a phone pushes music at the player over
// the network, so without one there is nothing to push it from.
static void dlna_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}

	bool want = !dlna_get_enabled();

	if (want) {
		if (!opmode_allows_wifi() || !opmode_allows_net_daemons()) {
			gui_notify_popup("opmode_wifi_blocked");
			return;
		}
		if (!dlna_available()) {
			gui_notify_popup("dlna_unavailable");
			return;
		}
		if (network_needed("quickpanel_dlna_only_works_over_wi_fi")) {
			return;
		}
	}

	dlna_set_enabled(want);
	toggled();
}

static void wifi_transfer_start_now(void *unused) {
	(void)unused;
	quickpanel_close();
	bool from_player = player_sheet_is_open();
	if (from_player) {
		player_sheet_close(false);
	}
	wifitransfer_page_open_started();
	if (from_player) {
		switcher_set_player_return(wifitransfer_screen);
	}
}

// Wi-Fi transfer. The server lives only as long as its page is open (see
// gui/wireless/wifitransfer.h), so switching it on opens the page with the
// server starting; switching it off stops it where it is. Same network gate as
// the three above.
static void wifi_transfer_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}

	if (wifitransfer_get_enabled()) {
		wifitransfer_page_stop();
		toggled();
		return;
	}
	if (!wifitransfer_available()) {
		gui_notify_popup("wifitransfer_unavailable");
		return;
	}
	if (!opmode_allows_wifi() || !opmode_allows_net_daemons()) {
		gui_notify_popup("opmode_wifi_blocked");
		return;
	}
	if (network_needed("quickpanel_wifitransfer_only_works_over_wi_fi")) {
		return;
	}

	quickpanel_close();
	// Its page is a page, and the file server claims the screen: the receiver
	// cannot follow, so leaving it is part of starting the transfer.
	if (receiver_session()) {
		leave_receiver_then(wifi_transfer_start_now, NULL);
		return;
	}
	wifi_transfer_start_now(NULL);
}

// The parametric equaliser, same contract as the graphic one beside it: a tap
// switches it, a hold opens its page.
static void peq_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	peq_set_enabled(!peq_get_enabled());
	toggled();
}

// The numbered PEQ control changes the whole profile, not the enable switch.
// The number is always visible; its fill follows the selected profile's own
// enable state. A hold opens the PEQ page without changing profiles.
static void peq_profile_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	int profile = peq_next_profile();
	toggled();
	char message[64];
	snprintf(message, sizeof(message), tr("peq_profile_name"), profile);
	toast_plain(message);
}

// Gapless, the switch on the playback options page: a tap flips it, a hold
// opens that page. Looked up at the press, like the sleep timer's page.
static void gapless_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	musicsettings_set_gapless_enabled(!musicsettings_gapless_enabled());
	toggled();
}

static void gapless_page_cb(lv_event_t *e) {
	(void)e;
	open_page(musicsettings_playback_screen());
}

static void gain_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (alsa_gain_level_count() == 3) {
		int next = (musicsettings_gain_level() + 1) % 3;
		musicsettings_set_gain_level(next);
		static const char *const gkeys[3] = {
			"musicsettings_gain_toast_low",
			"musicsettings_gain_toast_mid",
			"musicsettings_gain_toast_high",
		};
		toast_plain(gkeys[next]);
	} else {
		musicsettings_set_high_gain(!musicsettings_high_gain());
	}
	toggled();
}

// ---------------------------------------------------------------------------
// The second page
//
// The same contract as the first: a tap switches, a hold opens the page where
// the setting lives, and a hold that opened a page must not also switch.
// ---------------------------------------------------------------------------

// Airplane mode: Wi-Fi and Bluetooth off together, and back as they were.
//
// It is not a setting of its own, only a way of switching two others at once, so
// the button is lit while it is *true* -- the mode was asked for and both radios
// are still off. Turning either one back on from its own button (or from
// Settings) ends the mode without anybody having to say so, and the next tap
// starts it again instead of "restoring" what nobody switched off.
//
// What was on when the mode began is written down, so the way out puts back
// exactly that: a player that went into airplane mode with Bluetooth alone on
// comes out of it with Bluetooth alone on. Stored in the config because the
// radios' own state persists across a restart, and so must the memory of it.
static bool airplane_active(void) {
	return config_get_bool("quickpanel", "airplane", false) && !wifi_get_enabled() && !bluetooth_get_enabled();
}

static void airplane_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}

	// Only ever on the way in: with the radios off there is no receiver to hold.
	if (receiver_session()) {
		btreceiversession_end();
	}

	if (airplane_active()) {
		bool wifi_was = config_get_bool("quickpanel", "airplane_wifi", false);
		bool bt_was = config_get_bool("quickpanel", "airplane_bt", false);
		config_set_bool("quickpanel", "airplane", false);
		config_save();
		if (wifi_was && wifi_available() && opmode_allows_wifi()) {
			wifi_set_enabled(true);
		}
		if (bt_was && bluetooth_available() && opmode_allows_bluetooth()) {
			bluetooth_set_enabled(true);
		}
	} else {
		config_set_bool("quickpanel", "airplane_wifi", wifi_get_enabled());
		config_set_bool("quickpanel", "airplane_bt", bluetooth_get_enabled());
		config_set_bool("quickpanel", "airplane", true);
		config_save();
		if (wifi_get_enabled()) {
			wifi_set_enabled(false);
		}
		if (bluetooth_get_enabled()) {
			bluetooth_set_enabled(false);
		}
	}
	toggled();
	topbar_refresh_radios();
}

// The pages of the audio effects and of the power settings, looked up at the
// press: not every one of them exists when the buttons are made.
static void second_page_hold_cb(lv_event_t *e) {
	quickpanel_button_t which = (quickpanel_button_t)(intptr_t)lv_event_get_user_data(e);
	lv_obj_t *screen = NULL;
	switch (which) {
	case QP_BTN_CROSSFEED:
		screen = musicsettings_crossfeed_screen();
		break;
	case QP_BTN_SOUNDFIELD:
		screen = musicsettings_soundfield_screen();
		break;
	case QP_BTN_REPLAYGAIN:
	case QP_BTN_MONO:
		screen = musicsettings_playback_screen();
		break;
	case QP_BTN_KEYLOCK:
	case QP_BTN_LED:
		screen = powersettings_screen;
		break;
	default:
		break;
	}
	open_page(screen);
}

static void crossfeed_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	crossfeed_set_enabled(!crossfeed_get_enabled());
	toggled();
}

static void soundfield_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	soundfield_set_enabled(!soundfield_get_enabled());
	toggled();
}

static void mono_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	mono_set_enabled(!mono_get_enabled());
	toggled();
}

// Off, or back to whichever mode was last chosen -- track gain when none ever
// was -- exactly as the switch on the playback page does it. The track already
// loaded is measured again at once, or the switch would do nothing until the
// next song.
static void replaygain_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (replaygain_mode() != REPLAYGAIN_OFF) {
		replaygain_set_mode(REPLAYGAIN_OFF);
	} else {
		long last = config_get_int("audio", "replaygain_last", REPLAYGAIN_TRACK);
		if (last < REPLAYGAIN_TRACK || last > REPLAYGAIN_TRACK_WHEN_SHUFFLED) {
			last = REPLAYGAIN_TRACK;
		}
		replaygain_set_mode((replaygain_mode_t)last);
	}
	device_state_refresh_normalization();
	toggled();
}

// Locking the keys while the screen is off, so a player in a pocket does not
// skip tracks by itself. The power page's own switch writes the same two things.
static void keylock_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	config_set_bool("power", "lock_keys_screen_off", !config_get_bool("power", "lock_keys_screen_off", false));
	config_save();
	powersettings_apply();
	toggled();
}

static void led_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (config_get_bool("power", "led_stealth", false)) {
		// Keep the pre-Stealth preference. Long-press still opens Power.
		gui_notify_popup("power_led_stealth");
		return;
	}
	config_set_bool("power", "led_on", !config_get_bool("power", "led_on", true));
	config_save();
	powersettings_apply();
	toggled();
}

// The picture turned through 180 degrees, the touch panel with it. Where the
// display cannot do it the button says so and changes nothing, rather than
// saving a setting that does nothing.
static void rotate_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (!display_rotation_supported()) {
		gui_notify_popup("settings_rotation_unavailable");
		return;
	}
	int cur = display_get_rotation();
	int next = (cur == 90) ? 270 : (cur == 270) ? 90 : (cur == 180) ? 0 : 180;
	display_set_rotation(next);
	config_set_int("screen", "rotation", next);
	config_set_int("screen", "rotate_180", next == 180 ? 1 : 0);
	config_save();
	toggled();
}

// Not a switch: the screen goes to sleep, as it does on the power key. Music
// plays on. The sheet is put away first so that it is not what the screen wakes
// to.
static void screen_off_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	quickpanel_close();
	power_screen_off();
}

// Not a switch either: the menu a held power key brings up, with Power off and
// Reboot. Put in front of the page, as a confirmation is, and not under the
// sheet.
static void power_menu_clicked_cb(lv_event_t *e) {
	(void)e;
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	quickpanel_close();
	powermenu_show();
}

static void open_page_now(lv_obj_t *screen) {
	// The player is a sheet on the top layer, not a page: with it up, loading a
	// screen leaves the page behind the sheet, and closing the sheet puts its
	// own opener back, taking the page away again. So the sheet goes down
	// first, and leaving the page comes back into it -- the same route the
	// player's own menu takes to the queue and the track details.
	bool from_player = player_sheet_is_open();
	if (from_player) {
		player_sheet_close(false);
	}
	if (screen == lv_screen_active()) {
		return; // already there: switching would record a step nobody took
	}
	switch_screen(screen);
	if (from_player) {
		switcher_set_player_return(screen);
	}
}

static void open_page_after_receiver(void *screen) { open_page_now((lv_obj_t *)screen); }

static void open_page(lv_obj_t *screen) {
	long_press_consumed = true;
	quickpanel_close();
	if (!screen) {
		return;
	}
	// The receiver's own page is always a way back to it, never a page to
	// leave the receiver for -- including from the card's tap handler. It is
	// the one page the session does not have to be ended to reach.
	if (screen == btreceiverpage_screen) {
		open_page_now(screen);
		return;
	}
	// Every other hold on a button that opens a page comes through here, so
	// this is the one place the receiver has to be dealt with.
	if (screen != lv_screen_active() && receiver_session()) {
		if (page_serves_receiver(screen)) {
			btreceiversession_hold_for(screen);
			open_page_now(screen);
		} else {
			leave_receiver_then(open_page_after_receiver, screen);
		}
		return;
	}
	open_page_now(screen);
}

static void open_page_cb(lv_event_t *e) { open_page(lv_event_get_user_data(e)); }

static void sys_src_click_cb(lv_event_t *e) {
	(void)e;
	if (press_dragged) {
		return;
	}
	usbdac_state_t dac;
	usbdac_get_state(&dac);
	if (dac.active || dac.starting) {
		quickpanel_close();
		return;
	}
	if (btreceiver_is_active()) {
		open_page(btreceiverpage_screen);
		return;
	}
	if (qp_airplay_playing()) {
		open_page(airplay_screen);
		return;
	}
	if (dlna_get_enabled() && dlna_owns_playback()) {
		open_page(dlna_screen);
		return;
	}
	device_state_t st;
	device_state_get(&st);
	if (st.live || st.current_file[0]) {
		quickpanel_close();
		if (!player_sheet_is_open()) {
			player_sheet_open(true);
		}
	}
}

static void ext_pill_stop_confirmed(void *user) {
	(void)user;
	if (!sys_ext_pending_id[0]) return;
	if (extplugins_stop(sys_ext_pending_id)) {
		extpluginspage_refresh_all();
		toast_success(qp_tr("sd_plugins_stopped", "Đã dừng plugin", "Plugin stopped"));
	}
	sys_ext_pending_id[0] = '\0';
	refresh_sys_card(true);
}

static void ext_pill_click_cb(lv_event_t *e) {
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (press_dragged) {
		return;
	}
	int slot = (int)(intptr_t)lv_event_get_user_data(e);
	if (slot < 0 || slot >= QP_EXT_MAX || !sys_ext_id[slot][0]) {
		return;
	}
	snprintf(sys_ext_pending_id, sizeof(sys_ext_pending_id), "%s", sys_ext_id[slot]);
	const char *disp = sys_ext_pending_id;
	int n = extplugins_count();
	for (int i = 0; i < n; i++) {
		const extplugin_entry_t *ep = extplugins_at(i);
		if (ep && strcmp(ep->id, sys_ext_pending_id) == 0 && ep->name[0]) {
			disp = ep->name;
			break;
		}
	}
	char msg[200];
	snprintf(msg, sizeof(msg), qp_tr("qp_stop_plugin_msg", "Bạn có chắc muốn dừng plugin \"%s\"?", "Stop running plugin \"%s\"?"), disp);
	confirm_show(qp_tr("qp_stop_plugin_title", "Dừng plugin ngoài", "Stop external plugin"), msg,
				 qp_tr("sd_plugins_stop", "Dừng", "Stop"), ext_pill_stop_confirmed, NULL);
}

static void bg_pill_click_cb(lv_event_t *e) {
	if (long_press_consumed) {
		long_press_consumed = false;
		return;
	}
	if (press_dragged) {
		return;
	}
	int id = (int)(intptr_t)lv_event_get_user_data(e);
	switch (id) {
	case QP_BG_WIFI:
		wifi_clicked_cb(NULL);
		break;
	case QP_BG_BT:
		bt_clicked_cb(NULL);
		break;
	case QP_BG_NIIHUB:
		niihub_set_enabled(false);
		break;
	case QP_BG_SONIXLINK:
		sonixlink_clicked_cb(NULL);
		break;
	case QP_BG_TRANSFER:
		wifi_transfer_clicked_cb(NULL);
		break;
	case QP_BG_AIRPLAY:
		airplay_clicked_cb(NULL);
		break;
	case QP_BG_DLNA:
		dlna_clicked_cb(NULL);
		break;
	case QP_BG_BTREC:
		open_page(btreceiverpage_screen);
		return;
	case QP_BG_HIGHGAIN:
		gain_clicked_cb(NULL);
		break;
	case QP_BG_YT_KEEPALIVE:
		ytmusic_keepalive_set_enabled(false);
		toast_success(tr("ytmusic_keepalive"));
		break;
	case QP_BG_OTA_AUTO:
		ota_auto_set_enabled(false);
		toast_success(tr("qp_bg_ota_auto"));
		break;
	default:
		return;
	}
	refresh_sys_card(false);
}

static void sys_ota_view_cb(lv_event_t *e) {
	(void)e;
	if (press_dragged) return;
	quickpanel_close();
	ota_auto_open_pending();
}

static void sys_ota_skip_cb(lv_event_t *e) {
	(void)e;
	if (press_dragged) return;
	ota_auto_dismiss_pending();
	refresh_sys_card(false);
}

static void bg_pill_hold_cb(lv_event_t *e) {
	if (press_dragged) {
		return;
	}
	int id = (int)(intptr_t)lv_event_get_user_data(e);
	lv_obj_t *target = NULL;
	switch (id) {
	case QP_BG_WIFI:
		target = wifisettings_screen;
		break;
	case QP_BG_BT:
		target = btsettings_screen;
		break;
	case QP_BG_NIIHUB:
		target = niihub_screen;
		break;
	case QP_BG_SONIXLINK:
		target = sonixlink_screen;
		break;
	case QP_BG_TRANSFER:
		target = wifitransfer_screen;
		break;
	case QP_BG_AIRPLAY:
		target = airplay_screen;
		break;
	case QP_BG_DLNA:
		target = dlna_screen;
		break;
	case QP_BG_BTREC:
		target = btreceiverpage_screen;
		break;
	default:
		return;
	}
	if (target) {
		long_press_consumed = true;
		open_page(target);
	}
}

static lv_obj_t *make_usage_block(lv_obj_t *parent, lv_obj_t **title_out, lv_obj_t **val_out, lv_obj_t **bar_out) {
	lv_obj_t *box = lv_obj_create(parent);
	lv_obj_set_size(box, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(box, 0, 0);
	lv_obj_set_style_pad_all(box, 0, 0);
	lv_obj_set_style_pad_gap(box, 3, 0);
	lv_obj_set_scrollable(box, false);
	lv_obj_set_event_bubble(box, true);
	lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);

	lv_obj_t *top = lv_obj_create(box);
	lv_obj_set_size(top, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(top, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(top, 0, 0);
	lv_obj_set_style_pad_all(top, 0, 0);
	lv_obj_set_scrollable(top, false);
	lv_obj_set_event_bubble(top, true);
	lv_obj_set_flex_flow(top, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(top, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	const lv_font_t *tf = &font_ui_14;
	lv_obj_t *title = lv_label_create(top);
	lv_obj_set_style_text_font(title, tf, 0);
	lv_label_set_text(title, "");

	lv_obj_t *val = lv_label_create(top);
	lv_obj_set_style_text_font(val, tf, 0);
	lv_label_set_text(val, "--");

	lv_obj_t *bar = lv_bar_create(box);
	lv_obj_set_size(bar, lv_pct(100), qp_compact ? 6 : 8);
	lv_bar_set_range(bar, 0, 100);
	lv_bar_set_value(bar, 0, LV_ANIM_OFF);
	lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
	lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
	lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
	lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
	lv_obj_set_style_bg_color(bar, theme()->accent, LV_PART_INDICATOR);
	lv_obj_set_event_bubble(bar, true);

	*title_out = title;
	*val_out = val;
	*bar_out = bar;
	return box;
}

// The rounded surface each half of the panel sits on. Both cards are the same
// size and stack from the top of the sheet with one gap between them, so
// together they fill the screen instead of floating in the middle of it.
static lv_obj_t *make_card(lv_obj_t *parent, int width, int height, int top_y) {
	lv_obj_t *card = lv_obj_create(parent);
	lv_obj_set_ignore_layout(card, true);
	lv_obj_set_size(card, width, height);
	lv_obj_align(card, LV_ALIGN_TOP_MID, 0, top_y);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, qp_compact ? 12 : 20, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, card_padding, 0);
	lv_obj_set_scrollable(card, false);
	// Presses bubble to the sheet, whose drag handler carries the panel back out
	// from anywhere on it.
	lv_obj_set_event_bubble(card, true);
	return card;
}

// Adjusts card heights when one or both sliders are visible; the controls card
// always holds one row of three labeled buttons.
static void level_layout(void) {
	if (!controls_card || !np_card || !pages_view || !level_row || !volume_row) return;
	int rail_h = level_both && qp_compact && !qp_v3 ? 34 : level_row_h;
	int page_h = normal_page_h;
	int wanted = 2 * card_padding + page_h + rail_h + card_row_gap;
	if (level_both) wanted += rail_h + card_row_gap;
	int extra = level_both && wanted > card_h_rest ? wanted - card_h_rest : 0;
	int dots = pages_used > 1 ? dots_room : 0;
	card_h_base = card_h_rest + extra + dots;
	lv_obj_set_height(controls_card, card_h_base);
	lv_obj_set_y(np_card, card_top + card_h_base + card_gap);
	int np_h = np_card_h_rest - extra - dots;
	if (np_h < 90) np_h = 90;
	lv_obj_set_height(np_card, np_h);
	lv_obj_set_height(pages_view, page_h);
	for (int i = 0; i < QP_PAGE_COUNT; i++) if (page_row[i]) lv_obj_set_height(page_row[i], page_h);
	lv_obj_set_height(level_row, rail_h);
	lv_obj_set_height(volume_row, rail_h);
	if (level_slider) lv_obj_set_ext_click_area(level_slider, level_both && qp_compact ? 15 : 18);
	if (volume_slider) lv_obj_set_ext_click_area(volume_slider, level_both && qp_compact ? 15 : 18);
	lv_obj_set_hidden(volume_row, !level_both || edit_mode);
}

// Identical full-width rails: a 40 px row on the V1, with a 40 px
// touch target rather than a thin 10 px rail that needs a precise finger.
static lv_obj_t *make_level_row(lv_obj_t **icon_out, lv_obj_t **slider_out) {
	lv_obj_t *row = lv_obj_create(controls_card);
	lv_obj_set_size(row, lv_pct(100), level_row_h);
	lv_obj_set_style_bg_opa(row, 0, 0);
	lv_obj_set_style_border_width(row, 0, 0);
	lv_obj_set_style_pad_all(row, 0, 0);
	// The knob is 26 px across and centred on the value, so at full scale half of
	// it falls past the end of the track; the row clips its children, which would
	// slice the knob down the middle. Keeping the track 13 px short of the row's
	// right edge gives it room.
	lv_obj_set_style_pad_right(row, qp_v3 ? 13 : (qp_compact ? 12 : 15), 0);
	// The glyph cell is smaller than the old 30 px bitmap box; this keeps its
	// centre where it was, so the rail still starts in the same place.
	lv_obj_set_style_pad_left(row, qp_v3 ? 4 : (qp_compact ? 6 : 0), 0);
	lv_obj_set_style_pad_gap(row, qp_v3 ? 10 : (qp_compact ? 6 : 18), 0);
	lv_obj_set_scrollable(row, false);
	lv_obj_set_event_bubble(row, true);
	lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *icon = lv_image_create(row);
	lv_image_set_src(icon, &icon_sun);
	lv_obj_add_style(icon, &theme_style_icon, 0);
	lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, 0);
	// One fixed square cell for every glyph: the sun and the speaker are 30 px
	// sources, Soundfield is 46 px. CONTAIN scales whichever source is shown to
	// the same drawn size, and the flex row can no longer give the wider
	// Soundfield bitmap a wider cell -- which used to push its rail to the
	// right of the brightness and volume rails.
	int icon_side = qp_v3 ? 24 : (qp_compact ? 19 : 30);
	lv_obj_set_size(icon, icon_side, icon_side);
	lv_image_set_inner_align(icon, LV_IMAGE_ALIGN_CONTAIN);

	lv_obj_t *slider = lv_slider_create(row);
	// Keep the visual rail slim; the enlarged click area below makes it easier
	// to grab without making the knob look oversized against the track.
	lv_obj_set_height(slider, 10);
	lv_obj_set_flex_grow(slider, 1);
	lv_slider_set_range(slider, 1, 100);
	lv_obj_set_style_radius(slider, LV_RADIUS_CIRCLE, LV_PART_MAIN);
	lv_obj_set_style_bg_color(slider, theme()->text_secondary, LV_PART_MAIN);
	lv_obj_set_style_bg_opa(slider, LV_OPA_40, LV_PART_MAIN);
	lv_obj_set_style_radius(slider, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
	lv_obj_set_style_bg_color(slider, theme()->accent, LV_PART_INDICATOR);
	lv_obj_set_style_radius(slider, LV_RADIUS_CIRCLE, LV_PART_KNOB);
	lv_obj_set_style_bg_color(slider, lv_color_white(), LV_PART_KNOB);
	theme_apply_slider_knob(slider);
	lv_obj_set_style_pad_all(slider, qp_v3 ? 5 : (qp_compact ? 4 : 6), LV_PART_KNOB);
	lv_obj_set_style_shadow_width(slider, 8, LV_PART_KNOB);
	lv_obj_set_style_shadow_opa(slider, LV_OPA_30, LV_PART_KNOB);
	lv_obj_set_style_shadow_color(slider, lv_color_black(), LV_PART_KNOB);
	lv_obj_set_ext_click_area(slider, 18);
	lv_obj_add_event_cb(slider, level_changed_cb, LV_EVENT_VALUE_CHANGED, NULL);
	lv_obj_add_event_cb(slider, level_released_cb, LV_EVENT_RELEASED, NULL);

	*icon_out = icon;
	*slider_out = slider;
	return row;
}

// Liquid Glass: the control centre is a sheet over the live page, so a clear
// pane would show the whole menu straight through it (the shared screen style
// is zero-opacity under glass). Ground the sheet in the theme wallpaper over
// the dark ground -- opaque, softly dimmed -- so it reads as its own frosted
// pane and the page behind never shows. Same treatment as the Now Playing
// sheet (player_glass_background_apply). Other themes keep the shared style.
static void panel_glass_frost_apply(void) {
	if (!panel) {
		return;
	}
	if (theme_is_liquid_glass()) {
		lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
		lv_obj_set_style_bg_color(panel, theme()->screen_bg, 0);
		// The same wallpaper and dim the main menu wears (glassbg), so the
		// control centre is as dark as the page behind it -- opaque, never
		// see-through, and following the user's chosen background.
		lv_obj_set_style_bg_image_src(panel, glassbg_source(), 0);
		lv_obj_set_style_bg_image_recolor(panel, lv_color_black(), 0);
		lv_obj_set_style_bg_image_recolor_opa(panel, glassbg_dim_opa(), 0);
		lv_obj_set_style_bg_image_opa(panel, LV_OPA_COVER, 0);
	} else {
		lv_obj_remove_local_style_prop(panel, LV_STYLE_BG_IMAGE_SRC, 0);
		lv_obj_remove_local_style_prop(panel, LV_STYLE_BG_IMAGE_OPA, 0);
		lv_obj_remove_local_style_prop(panel, LV_STYLE_BG_IMAGE_RECOLOR, 0);
		lv_obj_remove_local_style_prop(panel, LV_STYLE_BG_IMAGE_RECOLOR_OPA, 0);
		lv_obj_remove_local_style_prop(panel, LV_STYLE_BG_OPA, 0);
		lv_obj_remove_local_style_prop(panel, LV_STYLE_BG_COLOR, 0);
	}
	for (int b = 0; b < QP_BTN_COUNT; b++) {
		if (tile_lbl[b]) {
			lv_obj_set_style_text_color(tile_lbl[b], theme()->text_primary, 0);
		}
	}
	refresh_sys_card_theme();
}

void quickpanel_init(gui_config_t *cfg) {
	panel_h = cfg->screen_height;
	qp_compact = cfg->screen_width < 360;
	qp_v3 = cfg->screen_width >= 300 && cfg->screen_width < 360;
	snprintf(qp_sd_root, sizeof(qp_sd_root), "%s", cfg->sd_root_path ? cfg->sd_root_path : "");
	// Which of the slider's three jobs it starts in. The setting is read again
	// when the sheet opens, so this only has to be right before the first pull.
	level_both = quickpanel_both_sliders();
	level_is_volume = level_mode() == QP_LEVEL_VOLUME;
	if (qp_v3) {
		circle_button_size = 50;
		circle_button_gap = 10;
		qp_buttons_per_line = QP_SLOT_VISIBLE;
		card_padding = 10;
		hint_strip_h = 22;
		card_top_gap = 4;
		card_gap = 8;
		card_row_gap = 7;
		dots_room = 12;
		level_row_h = 30;
		panel_pad_top = cfg->padding + 4;
		panel_pad_bottom = 6;
	} else {
		circle_button_size = qp_compact ? 44 : CIRCLE_BUTTON_SIZE;
		circle_button_gap = qp_compact ? 6 : CIRCLE_BUTTON_GAP;
		qp_buttons_per_line = QP_SLOT_VISIBLE;
		card_padding = qp_compact ? 6 : CARD_PADDING;
		hint_strip_h = qp_compact ? 24 : HINT_STRIP_H;
		card_top_gap = qp_compact ? 4 : CARD_TOP_GAP;
		card_gap = qp_compact ? 6 : CARD_GAP;
		card_row_gap = qp_compact ? 4 : CARD_ROW_GAP;
		dots_room = qp_compact ? 6 : DOTS_ROOM;
		level_row_h = qp_compact ? 24 : LEVEL_ROW_H;
		panel_pad_top = cfg->padding + (qp_compact ? 2 : 8);
		panel_pad_bottom = qp_compact ? 4 : PANEL_PAD_BOTTOM;
	}
	qp_tile_label_h = lv_font_get_line_height(qp_compact ? &font_ui_14 : &font_ui_16);
	qp_tile_h = circle_button_size + 4 + qp_tile_label_h;

	veil = lv_obj_create(lv_layer_top());
	lv_obj_set_size(veil, lv_pct(100), lv_pct(100));
	lv_obj_set_pos(veil, 0, 0);
	lv_obj_set_style_bg_opa(veil, LV_OPA_TRANSP, 0); // see anim_y_cb: it is a tap target, not a dimmer
	lv_obj_set_style_border_width(veil, 0, 0);
	lv_obj_set_style_radius(veil, 0, 0);
	lv_obj_set_style_pad_all(veil, 0, 0);
	lv_obj_set_scrollable(veil, false);
	lv_obj_set_hidden(veil, true);
	lv_obj_add_event_cb(veil, veil_clicked_cb, LV_EVENT_CLICKED, NULL);

	// The sheet fills the whole screen, iOS-control-centre style, and waits a
	// screen away from the edge it is pulled from: below the bottom in the stock
	// arrangement, above the top in the classic one.
	panel = lv_obj_create(veil);
	lv_obj_set_size(panel, cfg->screen_width, panel_h);
	lv_obj_set_pos(panel, 0, parked_y());
	lv_obj_add_style(panel, &theme_style_screen, 0);
	lv_obj_set_style_radius(panel, 0, 0);
	lv_obj_set_style_border_width(panel, 0, 0);
	lv_obj_set_style_pad_hor(panel, cfg->padding, 0);
	lv_obj_set_style_pad_top(panel, panel_pad_top, 0);
	lv_obj_set_style_pad_bottom(panel, panel_pad_bottom, 0);
	lv_obj_set_style_pad_gap(panel, 14, 0);
	lv_obj_set_scrollable(panel, false);
	lv_obj_set_event_bubble(panel, false);
	lv_obj_set_clickable(panel, true);
	lv_obj_add_event_cb(panel, panel_drag_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(panel, panel_drag_cb, LV_EVENT_PRESSING, NULL);
	lv_obj_add_event_cb(panel, panel_drag_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(panel, panel_drag_cb, LV_EVENT_PRESS_LOST, NULL);

	// Two cards stacked under the status bar, with the grabber in the strip
	// between: the bar first, then the grabber, a small gap, and the cards with
	// one gap between them. Regular panels split the remainder evenly; compact
	// panels give the 2x4 controls the larger share. All measurements are inside
	// the sheet's padding.
	int content_h = panel_h - panel_pad_top - panel_pad_bottom;
	// Where the status bar ends, in the content box's coordinates.
	bar_clear = cfg->top_bar_height - panel_pad_top;
	if (bar_clear < 0) {
		bar_clear = 0; // a bar shorter than the padding leaves nothing to clear
	}
	// The grabber's strip is under the status bar in the stock arrangement and
	// at the foot of the sheet in the classic one: the band is hint_strip_h
	// either way, so the cards get exactly the same room and only their place
	// moves. That is what lets the setting be switched without rebuilding the
	// page (see place_sheet()).
	card_top_stock = bar_clear + hint_strip_h + card_top_gap;
	card_top_classic = bar_clear + card_top_gap;
	int card_w = cfg->screen_width - 2 * cfg->padding;
	int cards_room = content_h - card_top_classic - card_gap - hint_strip_h;
	card_top = gestures_stock() ? card_top_stock : card_top_classic;
	int controls_h;
	int now_playing_h;
	if (qp_v3) {
		// One row of 3 labeled tiles (50 + 4 + ~18 = 72 px), slider, padding and gaps.
		controls_h = 2 * card_padding + qp_tile_h + card_row_gap + level_row_h + 4;
		if (controls_h > cards_room - 180) {
			controls_h = cards_room - 180;
		}
		now_playing_h = cards_room - controls_h;
	} else if (qp_compact) {
		controls_h = 2 * card_padding + qp_tile_h + card_row_gap + level_row_h + 8;
		if (controls_h > cards_room - 120) {
			controls_h = cards_room - 120;
		}
		now_playing_h = cards_room - controls_h;
	} else {
		controls_h = 2 * card_padding + qp_tile_h + card_row_gap + level_row_h + 24;
		if (controls_h < 180) {
			controls_h = 180;
		}
		now_playing_h = cards_room - controls_h;
	}

	// --- First card: the quick controls. ---
	controls_card = make_card(panel, card_w, controls_h, card_top);
	card_h_rest = controls_h;
	np_card_h_rest = now_playing_h;
	card_h_base = controls_h;
	lv_obj_set_flex_flow(controls_card, LV_FLEX_FLOW_COLUMN);
	// The level rows under the buttons. The second is optional (level_layout).
	// The buttons take the height
	// above it and their rows are centred in it, so a single row of four sits
	// midway between the top of the card and the slider. A fixed height and not
	// a share of the card, so the slider stays where it is whichever page
	// is showing.
	lv_obj_set_flex_align(controls_card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_gap(controls_card, card_row_gap, 0);
	int row_h = controls_h - 2 * card_padding - level_row_h - card_row_gap;
	normal_page_h = row_h;

	// The pages: a window the width of the card's inside, with the pages side by
	// side in it and a snap that holds it on one of them. Each page is a wrapping
	// flex of four to a line, whose lines are centred in the height, so a single
	// line of four sits midway between the top of the card and the slider.
	page_w = card_w - 2 * card_padding;
	qp_tile_w = (page_w - (QP_SLOT_VISIBLE - 1) * circle_button_gap) / QP_SLOT_VISIBLE;
	if (qp_tile_w < circle_button_size) {
		qp_tile_w = circle_button_size;
	}
	pages_view = lv_obj_create(controls_card);
	lv_obj_set_size(pages_view, page_w, row_h);
	lv_obj_set_style_bg_opa(pages_view, 0, 0);
	lv_obj_set_style_border_width(pages_view, 0, 0);
	lv_obj_set_style_pad_all(pages_view, 0, 0);
	lv_obj_set_style_pad_gap(pages_view, 0, 0);
	lv_obj_set_event_bubble(pages_view, true);
	lv_obj_set_flex_flow(pages_view, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(pages_view, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
	lv_obj_set_scroll_dir(pages_view, LV_DIR_HOR);
	lv_obj_set_scroll_snap_x(pages_view, LV_SCROLL_SNAP_START);
	lv_obj_set_scrollbar_mode(pages_view, LV_SCROLLBAR_MODE_OFF);
	lv_obj_set_scroll_elastic(pages_view, false);
	lv_obj_set_scroll_momentum(pages_view, false);
	lv_obj_set_scroll_one(pages_view, true);
	lv_obj_add_event_cb(pages_view, pages_scrolled_cb, LV_EVENT_SCROLL, NULL);
	lv_obj_add_event_cb(pages_view, pages_scrolled_cb, LV_EVENT_SCROLL_END, NULL);

	for (int i = 0; i < QP_PAGE_COUNT; i++) {
		lv_obj_t *page = lv_obj_create(pages_view);
		page_row[i] = page;
		lv_obj_set_size(page, page_w, row_h);
		lv_obj_set_style_bg_opa(page, 0, 0);
		lv_obj_set_style_border_width(page, 0, 0);
		lv_obj_set_style_pad_all(page, 0, 0);
		lv_obj_set_style_pad_gap(page, circle_button_gap, 0);
		lv_obj_set_scrollable(page, false);
		lv_obj_set_event_bubble(page, true);
		lv_obj_set_style_pad_row(page, circle_button_gap, 0);
		lv_obj_set_flex_flow(page, LV_FLEX_FLOW_ROW);
		lv_obj_set_flex_align(page, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	}
	// Every button is made on the first page and moved to its own by order_apply().
	lv_obj_t *row = page_row[0];

	// The radios: a tap switches them, a hold opens their page, the same contract
	// MSEB and the equalizer use.
	wifi_btn = make_quick_tile(row, QP_BTN_WIFI, &icon_wifi);
	lv_obj_add_event_cb(wifi_btn, wifi_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(wifi_btn, open_page_cb, LV_EVENT_LONG_PRESSED, wifisettings_screen);

	bt_btn = make_quick_tile(row, QP_BTN_BLUETOOTH, &icon_bluetooth);
	lv_obj_add_event_cb(bt_btn, bt_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(bt_btn, open_page_cb, LV_EVENT_LONG_PRESSED, btsettings_screen);

	// AirPlay sits beside the other two radios because it is a switch to reach
	// while doing something else, not a page to enter. Same contract as Wi-Fi and
	// Bluetooth: tap switches it, long press opens the page, which remains where
	// the incoming stream is shown.
	airplay_btn = make_quick_tile(row, QP_BTN_AIRPLAY, &icon_airplay_quick);
	lv_obj_add_event_cb(airplay_btn, airplay_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(airplay_btn, open_page_cb, LV_EVENT_LONG_PRESSED, airplay_screen);

	// MSEB and the equalizer: tap to switch on or off, hold to open the page.
	mseb_btn = make_quick_tile(row, QP_BTN_MSEB, &icon_mseb);
	lv_obj_add_event_cb(mseb_btn, mseb_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(mseb_btn, open_page_cb, LV_EVENT_LONG_PRESSED, musicsettings_mseb_screen());
	lv_obj_set_hidden(tile_widget(QP_BTN_MSEB), !addons_enabled("mseb")); // a module off has no button

	eq_btn = make_quick_tile(row, QP_BTN_EQ, &icon_equalizer);
	lv_obj_add_event_cb(eq_btn, eq_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(eq_btn, open_page_cb, LV_EVENT_LONG_PRESSED, musicsettings_eq_screen());
	lv_obj_set_hidden(tile_widget(QP_BTN_EQ), !addons_enabled("eq"));

	// Crossfade, same contract: tap switches it, hold opens its page.
	fade_btn = make_quick_tile(row, QP_BTN_FADE, &icon_fade_track);
	lv_obj_add_event_cb(fade_btn, fade_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(fade_btn, open_page_cb, LV_EVENT_LONG_PRESSED, musicsettings_fade_screen());

	// Gain is the odd control: two states rather than on and off, so the glyph
	// itself changes and the accent marks only the loud one. Low gain is not
	// "off", it is the normal setting.
	gain_btn = make_quick_tile(row, QP_BTN_GAIN, &icon_low_gain);
	lv_obj_add_event_cb(gain_btn, gain_clicked_cb, LV_EVENT_CLICKED, NULL);

	// Line out: a tap switches the jack between headphones and an amplifier.
	lineout_btn = make_quick_tile(row, QP_BTN_LINEOUT, &icon_lineout);
	lv_obj_add_event_cb(lineout_btn, lineout_clicked_cb, LV_EVENT_CLICKED, NULL);

	sonixlink_btn = make_quick_tile(row, QP_BTN_SONIXLINK, &icon_sonixlink_quick);
	lv_obj_add_event_cb(sonixlink_btn, sonixlink_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(sonixlink_btn, open_page_cb, LV_EVENT_LONG_PRESSED, sonixlink_screen);

	peq_btn = make_quick_tile(row, QP_BTN_PEQ, &icon_peq_quick);
	lv_obj_add_event_cb(peq_btn, peq_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(peq_btn, open_page_cb, LV_EVENT_LONG_PRESSED, peqpage_screen());
	lv_obj_set_hidden(tile_widget(QP_BTN_PEQ), !addons_enabled("peq"));

	peq_profile_btn = make_quick_tile(row, QP_BTN_PEQ_PROFILE, &icon_peq_quick);
	lv_obj_t *profile_icon = lv_obj_get_child(peq_profile_btn, 0);
	place_peq_profile_icon(profile_icon);
	lv_obj_t *profile_number = lv_label_create(peq_profile_btn);
	lv_obj_set_style_text_font(profile_number, qp_v3 ? &font_ui_16 : (qp_compact ? &font_ui_14 : &font_ui_24), 0);
	lv_obj_align(profile_number, LV_ALIGN_BOTTOM_MID, 0, qp_v3 ? -4 : (qp_compact ? -2 : -8));
	lv_obj_add_event_cb(peq_profile_btn, peq_profile_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(peq_profile_btn, open_page_cb, LV_EVENT_LONG_PRESSED, peqpage_screen());
	lv_obj_set_hidden(tile_widget(QP_BTN_PEQ_PROFILE), !addons_enabled("peq"));

	dlna_btn = make_quick_tile(row, QP_BTN_DLNA, &icon_dlna_quick);
	lv_obj_add_event_cb(dlna_btn, dlna_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(dlna_btn, open_page_cb, LV_EVENT_LONG_PRESSED, dlna_screen);

	// Each of the three opens, on a long press, the page of its own kind of
	// listening, where its length is chosen.
	sleep_music_btn = make_quick_tile(row, QP_BTN_SLEEP_MUSIC, &icon_sleep_music_quick);
	lv_obj_add_event_cb(sleep_music_btn, sleep_music_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(sleep_music_btn, sleep_page_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)SLEEPTIMER_MUSIC);

	sleep_audiobook_btn = make_quick_tile(row, QP_BTN_SLEEP_AUDIOBOOK, &icon_sleep_audiobook_quick);
	lv_obj_add_event_cb(sleep_audiobook_btn, sleep_audiobook_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(sleep_audiobook_btn, sleep_page_cb, LV_EVENT_LONG_PRESSED,
						(void *)(intptr_t)SLEEPTIMER_AUDIOBOOK);

	sleep_podcast_btn = make_quick_tile(row, QP_BTN_SLEEP_PODCAST, &icon_sleep_podcast_quick);
	lv_obj_add_event_cb(sleep_podcast_btn, sleep_podcast_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(sleep_podcast_btn, sleep_page_cb, LV_EVENT_LONG_PRESSED,
						(void *)(intptr_t)SLEEPTIMER_PODCAST);

	// A tap opens the page with the server starting; a hold opens it as it is.
	wifi_transfer_btn = make_quick_tile(row, QP_BTN_WIFI_TRANSFER, &icon_wifi_transfer_quick);
	lv_obj_add_event_cb(wifi_transfer_btn, wifi_transfer_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(wifi_transfer_btn, open_page_cb, LV_EVENT_LONG_PRESSED, wifitransfer_screen);

	gapless_btn = make_quick_tile(row, QP_BTN_GAPLESS, &icon_gapless_off_quick);
	lv_obj_add_event_cb(gapless_btn, gapless_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(gapless_btn, gapless_page_cb, LV_EVENT_LONG_PRESSED, NULL);

	// Extra toggles. Where there is a page behind a setting, a hold opens it.
	airplane_btn = make_quick_tile(row, QP_BTN_AIRPLANE, &icon_airplane_quick);
	lv_obj_add_event_cb(airplane_btn, airplane_clicked_cb, LV_EVENT_CLICKED, NULL);

	crossfeed_btn = make_quick_tile(row, QP_BTN_CROSSFEED, &icon_crossfeed_quick);
	lv_obj_add_event_cb(crossfeed_btn, crossfeed_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(crossfeed_btn, second_page_hold_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)QP_BTN_CROSSFEED);

	soundfield_btn = make_quick_tile(row, QP_BTN_SOUNDFIELD, &icon_soundfield_quick);
	lv_obj_add_event_cb(soundfield_btn, soundfield_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(soundfield_btn, second_page_hold_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)QP_BTN_SOUNDFIELD);

	replaygain_btn = make_quick_tile(row, QP_BTN_REPLAYGAIN, &icon_replaygain_quick);
	lv_obj_add_event_cb(replaygain_btn, replaygain_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(replaygain_btn, second_page_hold_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)QP_BTN_REPLAYGAIN);

	mono_btn = make_quick_tile(row, QP_BTN_MONO, &icon_mono_quick);
	lv_obj_add_event_cb(mono_btn, mono_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(mono_btn, second_page_hold_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)QP_BTN_MONO);

	keylock_btn = make_quick_tile(row, QP_BTN_KEYLOCK, &icon_keylock_quick);
	lv_obj_add_event_cb(keylock_btn, keylock_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(keylock_btn, second_page_hold_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)QP_BTN_KEYLOCK);

	led_btn = make_quick_tile(row, QP_BTN_LED, &icon_led_quick);
	lv_obj_add_event_cb(led_btn, led_clicked_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(led_btn, second_page_hold_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)QP_BTN_LED);

	rotate_btn = make_quick_tile(row, QP_BTN_ROTATE, &icon_rotate_quick);
	lv_obj_add_event_cb(rotate_btn, rotate_clicked_cb, LV_EVENT_CLICKED, NULL);

	screen_off_btn = make_quick_tile(row, QP_BTN_SCREEN_OFF, &icon_screen_off_quick);
	lv_obj_add_event_cb(screen_off_btn, screen_off_clicked_cb, LV_EVENT_CLICKED, NULL);

	power_btn = make_quick_tile(row, QP_BTN_POWER, &icon_power_menu_quick);
	lv_obj_add_event_cb(power_btn, power_menu_clicked_cb, LV_EVENT_CLICKED, NULL);

	level_row = make_level_row(&level_icon, &level_slider);
	volume_row = make_level_row(&volume_icon, &volume_slider);
	lv_obj_set_hidden(volume_row, true);

	// The dots: a short row of them in the band under the slider -- the room the
	// card gains for them and the card's bottom padding. The dots are what is
	// seen; the strip round them, the whole band high, is what a tap finds, and a
	// tap turns to the next page. Presses bubble on to the sheet, so a drag
	// starting on it is the same drag as anywhere else.
	page_dots = lv_obj_create(controls_card);
	lv_obj_set_ignore_layout(page_dots, true);
	lv_obj_set_size(page_dots, 160, dots_room + card_padding);
	lv_obj_align(page_dots, LV_ALIGN_BOTTOM_MID, 0, card_padding);
	lv_obj_set_style_bg_opa(page_dots, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(page_dots, 0, 0);
	lv_obj_set_style_shadow_width(page_dots, 0, 0);
	lv_obj_set_style_pad_all(page_dots, 0, 0);
	lv_obj_set_style_pad_column(page_dots, qp_compact ? 6 : 10, 0);
	lv_obj_set_scrollable(page_dots, false);
	lv_obj_set_event_bubble(page_dots, true);
	lv_obj_set_flex_flow(page_dots, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(page_dots, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_add_event_cb(page_dots, page_dots_clicked_cb, LV_EVENT_CLICKED, NULL);

	for (int i = 0; i < QP_PAGE_COUNT; i++) {
		page_dot[i] = lv_obj_create(page_dots);
		int dot = qp_v3 ? 6 : (qp_compact ? 5 : 8);
		lv_obj_set_size(page_dot[i], dot, dot);
		lv_obj_set_style_radius(page_dot[i], LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_border_width(page_dot[i], 0, 0);
		lv_obj_set_style_shadow_width(page_dot[i], 0, 0);
		lv_obj_set_style_pad_all(page_dot[i], 0, 0);
		lv_obj_set_clickable(page_dot[i], false);
	}

	// Edit mode (see the note over edit_set): the long press that starts it, and
	// the Done button that stands where the slider does while it lasts.
	lv_obj_add_event_cb(controls_card, edit_enter_cb, LV_EVENT_LONG_PRESSED, NULL);
	edit_done = lv_btn_create(controls_card);
	lv_obj_set_size(edit_done, lv_pct(60), level_row_h);
	lv_obj_set_style_radius(edit_done, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_shadow_width(edit_done, 0, 0);
	lv_obj_set_event_bubble(edit_done, true);
	lv_obj_add_event_cb(edit_done, edit_done_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *done_label = lv_label_create(edit_done);
	lv_label_set_text(done_label, tr("done"));
	lv_obj_set_style_text_font(done_label, qp_v3 ? &font_ui_16 : (qp_compact ? &font_ui_14 : &font_ui_24), 0);
	lv_obj_center(done_label);
	lv_obj_set_hidden(edit_done, true);

	// --- Second card: System status, active source & background thermal monitor. ---
	np_card = make_card(panel, card_w, now_playing_h, card_top + controls_h + card_gap);
	lv_obj_set_flex_flow(np_card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(np_card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
	lv_obj_set_style_pad_gap(np_card, qp_v3 ? 6 : (qp_compact ? 5 : 12), 0);
	lv_obj_set_scrollable(np_card, true);
	lv_obj_set_scroll_dir(np_card, LV_DIR_VER);
	lv_obj_set_scrollbar_mode(np_card, LV_SCROLLBAR_MODE_AUTO);

	sys_ota_row = lv_obj_create(np_card);
	lv_obj_set_size(sys_ota_row, lv_pct(100), qp_v3 ? 34 : 38);
	lv_obj_set_style_radius(sys_ota_row, 10, 0);
	lv_obj_set_style_border_width(sys_ota_row, 1, 0);
	lv_obj_set_style_shadow_width(sys_ota_row, 0, 0);
	lv_obj_set_style_pad_hor(sys_ota_row, 8, 0);
	lv_obj_set_style_pad_ver(sys_ota_row, 0, 0);
	lv_obj_set_style_pad_gap(sys_ota_row, 6, 0);
	lv_obj_set_scrollable(sys_ota_row, false);
	lv_obj_set_clickable(sys_ota_row, true);
	lv_obj_set_event_bubble(sys_ota_row, false);
	lv_obj_set_flex_flow(sys_ota_row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(sys_ota_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_add_event_cb(sys_ota_row, sys_ota_view_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_set_hidden(sys_ota_row, true);

	sys_ota_lbl = lv_label_create(sys_ota_row);
	lv_obj_set_flex_grow(sys_ota_lbl, 1);
	lv_obj_set_height(sys_ota_lbl, lv_font_get_line_height(&font_ui_14));
	lv_obj_set_style_text_font(sys_ota_lbl, &font_ui_14, 0);
	scrolltext_apply(sys_ota_lbl);

	sys_ota_view_btn = lv_btn_create(sys_ota_row);
	lv_obj_set_size(sys_ota_view_btn, LV_SIZE_CONTENT, 24);
	lv_obj_set_style_radius(sys_ota_view_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_hor(sys_ota_view_btn, 9, 0);
	lv_obj_set_style_pad_ver(sys_ota_view_btn, 0, 0);
	lv_obj_set_style_shadow_width(sys_ota_view_btn, 0, 0);
	lv_obj_set_event_bubble(sys_ota_view_btn, false);
	lv_obj_add_event_cb(sys_ota_view_btn, sys_ota_view_cb, LV_EVENT_CLICKED, NULL);
	sys_ota_view_lbl = lv_label_create(sys_ota_view_btn);
	lv_obj_set_style_text_font(sys_ota_view_lbl, &font_ui_14, 0);
	lv_label_set_text(sys_ota_view_lbl, tr("ota_banner_view"));
	lv_obj_center(sys_ota_view_lbl);

	sys_ota_skip_btn = lv_btn_create(sys_ota_row);
	lv_obj_set_size(sys_ota_skip_btn, 24, 24);
	lv_obj_set_style_radius(sys_ota_skip_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_all(sys_ota_skip_btn, 0, 0);
	lv_obj_set_style_shadow_width(sys_ota_skip_btn, 0, 0);
	lv_obj_set_event_bubble(sys_ota_skip_btn, false);
	lv_obj_add_event_cb(sys_ota_skip_btn, sys_ota_skip_cb, LV_EVENT_CLICKED, NULL);
	sys_ota_skip_lbl = lv_label_create(sys_ota_skip_btn);
	lv_obj_set_style_text_font(sys_ota_skip_lbl, &font_ui_14, 0);
	lv_label_set_text(sys_ota_skip_lbl, "×");
	lv_obj_center(sys_ota_skip_lbl);

	make_usage_block(np_card, &sys_ram_title, &sys_ram_val, &sys_ram_bar);
	make_usage_block(np_card, &sys_sd_title, &sys_sd_val, &sys_sd_bar);

	sys_src_row = lv_obj_create(np_card);
	lv_obj_set_size(sys_src_row, lv_pct(100), qp_v3 ? 28 : (qp_compact ? 28 : 44));
	lv_obj_set_style_radius(sys_src_row, qp_compact ? 8 : 12, 0);
	lv_obj_set_style_border_width(sys_src_row, 0, 0);
	lv_obj_set_style_shadow_width(sys_src_row, 0, 0);
	lv_obj_set_style_pad_hor(sys_src_row, qp_compact ? 8 : 12, 0);
	lv_obj_set_style_pad_ver(sys_src_row, 0, 0);
	lv_obj_set_scrollable(sys_src_row, false);
	lv_obj_set_clickable(sys_src_row, true);
	lv_obj_set_event_bubble(sys_src_row, true);
	lv_obj_set_flex_flow(sys_src_row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(sys_src_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_gap(sys_src_row, 8, 0);
	lv_obj_add_event_cb(sys_src_row, circle_guard_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(sys_src_row, sys_src_click_cb, LV_EVENT_CLICKED, NULL);

	sys_src_tag = lv_label_create(sys_src_row);
	lv_obj_set_style_text_font(sys_src_tag, &font_ui_14, 0);
	lv_label_set_text(sys_src_tag, qp_tr("qp_source", "Nguồn phát", "Source"));

	sys_src_val = lv_label_create(sys_src_row);
	lv_obj_set_flex_grow(sys_src_val, 1);
	lv_obj_set_height(sys_src_val, lv_font_get_line_height(qp_compact ? &font_ui_14 : &font_ui_16));
	lv_obj_set_style_text_font(sys_src_val, qp_compact ? &font_ui_14 : &font_ui_16, 0);
	lv_obj_set_style_text_align(sys_src_val, LV_TEXT_ALIGN_RIGHT, 0);
	scrolltext_apply(sys_src_val);
	scrolltext_set(sys_src_val, qp_tr("qp_source_idle", "Đang chờ", "Idle"));

	sys_opmode_row = lv_obj_create(np_card);
	lv_obj_set_size(sys_opmode_row, lv_pct(100), qp_v3 ? 28 : (qp_compact ? 28 : 44));
	lv_obj_set_style_radius(sys_opmode_row, qp_compact ? 8 : 12, 0);
	lv_obj_set_style_border_width(sys_opmode_row, 0, 0);
	lv_obj_set_style_shadow_width(sys_opmode_row, 0, 0);
	lv_obj_set_style_pad_hor(sys_opmode_row, qp_compact ? 8 : 12, 0);
	lv_obj_set_style_pad_ver(sys_opmode_row, 0, 0);
	lv_obj_set_scrollable(sys_opmode_row, false);
	lv_obj_set_clickable(sys_opmode_row, true);
	lv_obj_set_event_bubble(sys_opmode_row, true);
	lv_obj_set_flex_flow(sys_opmode_row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(sys_opmode_row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_gap(sys_opmode_row, 8, 0);
	lv_obj_add_event_cb(sys_opmode_row, circle_guard_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_add_event_cb(sys_opmode_row, open_page_cb, LV_EVENT_CLICKED, opmodepage_screen);

	sys_opmode_tag = lv_label_create(sys_opmode_row);
	lv_obj_set_style_text_font(sys_opmode_tag, &font_ui_14, 0);
	lv_label_set_text(sys_opmode_tag, tr("opmode_cc_label"));

	sys_opmode_val = lv_label_create(sys_opmode_row);
	lv_obj_set_flex_grow(sys_opmode_val, 1);
	lv_obj_set_height(sys_opmode_val, lv_font_get_line_height(qp_compact ? &font_ui_14 : &font_ui_16));
	lv_obj_set_style_text_font(sys_opmode_val, qp_compact ? &font_ui_14 : &font_ui_16, 0);
	lv_obj_set_style_text_align(sys_opmode_val, LV_TEXT_ALIGN_RIGHT, 0);
	scrolltext_apply(sys_opmode_val);
	scrolltext_set(sys_opmode_val, tr(opmode_name_key(opmode_get())));

	sys_bg_hdr = lv_label_create(np_card);
	lv_obj_set_style_text_font(sys_bg_hdr, &font_ui_14, 0);
	lv_label_set_text(sys_bg_hdr, qp_tr("qp_bg_running", "Chạy ngầm / Nguồn nhiệt", "Background / Heat"));

	sys_bg_wrap = lv_obj_create(np_card);
	lv_obj_set_width(sys_bg_wrap, lv_pct(100));
	lv_obj_set_height(sys_bg_wrap, LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(sys_bg_wrap, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(sys_bg_wrap, 0, 0);
	lv_obj_set_style_pad_all(sys_bg_wrap, 0, 0);
	lv_obj_set_style_pad_bottom(sys_bg_wrap, 4, 0);
	lv_obj_set_style_pad_gap(sys_bg_wrap, qp_compact ? 6 : 8, 0);
	lv_obj_set_scrollable(sys_bg_wrap, false);
	lv_obj_set_event_bubble(sys_bg_wrap, true);
	lv_obj_set_flex_flow(sys_bg_wrap, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(sys_bg_wrap, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

	for (int i = 0; i < QP_BG_COUNT; i++) {
		lv_obj_t *pill = lv_btn_create(sys_bg_wrap);
		lv_obj_set_size(pill, LV_SIZE_CONTENT, qp_compact ? 24 : 32);
		lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_border_width(pill, 1, 0);
		lv_obj_set_style_shadow_width(pill, 0, 0);
		lv_obj_set_style_pad_hor(pill, qp_compact ? 9 : 12, 0);
		lv_obj_set_style_pad_ver(pill, 0, 0);
		lv_obj_set_event_bubble(pill, true);
		lv_obj_add_event_cb(pill, circle_guard_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_add_event_cb(pill, circle_guard_cb, LV_EVENT_LONG_PRESSED, NULL);
		lv_obj_add_event_cb(pill, bg_pill_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
		if (i != QP_BG_HIGHGAIN && i != QP_BG_YT_KEEPALIVE && i != QP_BG_OTA_AUTO) {
			lv_obj_add_event_cb(pill, bg_pill_hold_cb, LV_EVENT_LONG_PRESSED, (void *)(intptr_t)i);
		}
		lv_obj_t *lbl = lv_label_create(pill);
		lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
		lv_label_set_text(lbl, bg_pill_label_text(i));
		lv_obj_center(lbl);
		lv_obj_set_hidden(pill, true);
		sys_bg_pill[i] = pill;
		sys_bg_pill_lbl[i] = lbl;
	}

	for (int i = 0; i < QP_EXT_MAX; i++) {
		lv_obj_t *pill = lv_btn_create(sys_bg_wrap);
		lv_obj_set_size(pill, LV_SIZE_CONTENT, qp_compact ? 24 : 32);
		lv_obj_set_style_radius(pill, LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_border_width(pill, 1, 0);
		lv_obj_set_style_shadow_width(pill, 0, 0);
		lv_obj_set_style_pad_hor(pill, qp_compact ? 9 : 12, 0);
		lv_obj_set_style_pad_ver(pill, 0, 0);
		lv_obj_set_event_bubble(pill, true);
		lv_obj_add_event_cb(pill, circle_guard_cb, LV_EVENT_CLICKED, NULL);
		lv_obj_add_event_cb(pill, circle_guard_cb, LV_EVENT_LONG_PRESSED, NULL);
		lv_obj_add_event_cb(pill, ext_pill_click_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
		lv_obj_t *lbl = lv_label_create(pill);
		lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
		lv_label_set_text(lbl, "");
		lv_obj_center(lbl);
		lv_obj_set_hidden(pill, true);
		sys_ext_pill[i] = pill;
		sys_ext_pill_lbl[i] = lbl;
	}

	sys_bg_none = lv_obj_create(sys_bg_wrap);
	lv_obj_set_size(sys_bg_none, LV_SIZE_CONTENT, qp_compact ? 24 : 32);
	lv_obj_set_style_radius(sys_bg_none, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_border_width(sys_bg_none, 1, 0);
	lv_obj_set_style_shadow_width(sys_bg_none, 0, 0);
	lv_obj_set_style_pad_hor(sys_bg_none, qp_compact ? 10 : 14, 0);
	lv_obj_set_style_pad_ver(sys_bg_none, 0, 0);
	lv_obj_set_scrollable(sys_bg_none, false);
	lv_obj_set_clickable(sys_bg_none, false);
	lv_obj_set_event_bubble(sys_bg_none, true);
	sys_bg_none_lbl = lv_label_create(sys_bg_none);
	lv_obj_set_style_text_font(sys_bg_none_lbl, &font_ui_14, 0);
	lv_label_set_text(sys_bg_none_lbl, qp_tr("qp_bg_none", "Không có tiến trình nóng máy", "No active heat sources"));
	lv_obj_center(sys_bg_none_lbl);

	refresh_sys_card_theme();
	refresh_sys_card(true);

	// --- The way out: a short bar at the edge the sheet is dragged out by -- a
	// home-indicator rather than a chevron, because it reads as "drag me"
	// instead of "press me" and dragging is what actually closes the panel.
	// Which edge that is depends on the arrangement: the foot of the sheet in
	// the stock one, under the status bar in the classic one. The line is not
	// clickable: a finger landing on it talks to the surface underneath, where
	// the gesture lives.
	grabber = lv_obj_create(panel);
	lv_obj_set_ignore_layout(grabber, true);
	lv_obj_set_size(grabber, 140, hint_strip_h - 8);
	// Placed by place_sheet() for whichever arrangement is in force: clear of the
	// status bar and over the first card in the stock one, flush with the foot of
	// the sheet in the classic one. Either way the band is hint_strip_h and the
	// line is hint_strip_h - 8 tall, so it sits in the middle of what is left.
	lv_obj_align(grabber, LV_ALIGN_TOP_MID, 0, bar_clear);
	lv_obj_set_style_bg_opa(grabber, LV_OPA_TRANSP, 0);
	lv_obj_set_style_shadow_width(grabber, 0, 0);
	lv_obj_set_style_border_width(grabber, 0, 0);
	lv_obj_set_style_pad_all(grabber, 0, 0);
	lv_obj_set_clickable(grabber, false);
	lv_obj_set_scrollable(grabber, false);

	lv_obj_t *hint = lv_image_create(grabber);
	lv_image_set_src(hint, &icon_control_center_line);
	lv_obj_add_style(hint, &theme_style_icon, 0);
	lv_obj_set_style_image_opa(hint, LV_OPA_60, 0);
	lv_obj_center(hint);

	// Built in the order above, then arranged into the user's -- see
	// Settings > More > Control centre. Last, once the pages and the dots
	// exist to arrange.
	order_load();
	order_apply();

	// The cards and the grabber for the arrangement in force at startup. Every
	// open asks again, so switching the setting needs no rebuild.
	place_sheet();
	panel_glass_frost_apply();
	// Follow the palette: a theme switch while the sheet is parked must still
	// drop (or restore) the frosted ground before the next open.
	theme_register_refresh(panel_glass_frost_apply);

	poll_timer = lv_timer_create(poll_cb, PANEL_POLL_MS, NULL);
	lv_timer_pause(poll_timer);

	// The way in. Watched on every pointer the interface has -- on the device the
	// touch panel, in the simulator the mouse -- because there is no object of
	// the interface to hang it on: see the note over edge_indev_cb.
	edge_timer = lv_timer_create(edge_poll_cb, QP_EDGE_POLL_MS, NULL);
	lv_timer_pause(edge_timer);
	for (lv_indev_t *indev = lv_indev_get_next(NULL); indev; indev = lv_indev_get_next(indev)) {
		if (lv_indev_get_type(indev) == LV_INDEV_TYPE_POINTER) {
			lv_indev_add_event_cb(indev, edge_indev_cb, LV_EVENT_ALL, NULL);
		}
	}
}
