#include "gbapage.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lvgl/lvgl.h"

#include "src/gui/fonts/fonts.h"
#include "src/gui/gba/gbaplay.h"
#include "src/gui/gba/gbasettings.h"
#include "src/gui/nowplaying/cover.h"
#include "src/gui/nowplaying/coverloader.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/lang.h"
#include "src/system/device/power.h"
#include "src/system/gba/gbadb.h"

lv_obj_t *gbapage_screen;

#define ART_SLOTS    COVERLOADER_GEARBOY_COUNT
#define ART_SIDE_MAX 160

static lv_obj_t *list_box;
static lv_obj_t *status_label;
static lv_timer_t *art_timer;

static gbarom_t *roms;
static int rom_count;
static lv_obj_t **tiles;
static lv_obj_t **art_images;
static lv_obj_t **art_placeholders;
static cover_image_t *covers;
static bool *cover_finished;
static int slot_rom[ART_SLOTS];
static int art_side_px = 110;

static uint32_t scan_generation;
static bool scanning;

typedef struct {
	uint32_t generation;
	gbarom_t *list;
	int count;
	bool ok;
} gba_scan_result_t;

static void open_rom_cb(lv_event_t *e) {
	if (switcher_back_drag_active() || player_sheet_drag_active()) {
		return;
	}
	int index = (int)(intptr_t)lv_event_get_user_data(e);
	if (index >= 0 && index < rom_count && roms) {
		gbaplay_open(roms[index].path, roms[index].name);
	}
}

static void release_art(void) {
	for (int slot = 0; slot < ART_SLOTS; slot++) {
		coverloader_release(COVERLOADER_GEARBOY_BASE + slot);
		slot_rom[slot] = -1;
	}
	for (int i = 0; i < rom_count; i++) {
		if (covers && covers[i].pixels) {
			cover_free(&covers[i]);
			memset(&covers[i], 0, sizeof(covers[i]));
		}
		if (cover_finished) {
			cover_finished[i] = false;
		}
	}
}

static void free_grid_data(void) {
	release_art();
	free(tiles);
	free(art_images);
	free(art_placeholders);
	free(covers);
	free(cover_finished);
	tiles = NULL;
	art_images = NULL;
	art_placeholders = NULL;
	covers = NULL;
	cover_finished = NULL;
}

static void make_tile(int index, int tile_w, int tile_h) {
	const gbarom_t *rom = &roms[index];
	lv_obj_t *tile = lv_btn_create(list_box);
	lv_obj_set_size(tile, tile_w, tile_h);
	lv_obj_add_style(tile, &theme_style_card, 0);
	lv_obj_add_style(tile, &theme_style_card_pressed, LV_STATE_PRESSED);
	lv_obj_set_style_radius(tile, 12, 0);
	lv_obj_set_style_border_width(tile, 0, 0);
	lv_obj_set_style_shadow_width(tile, 0, 0);
	lv_obj_set_style_pad_hor(tile, 10, 0);
	lv_obj_set_style_pad_top(tile, 12, 0);
	lv_obj_set_style_pad_bottom(tile, 10, 0);
	lv_obj_set_style_pad_row(tile, 10, 0);
	lv_obj_set_scrollable(tile, false);
	lv_obj_set_flex_flow(tile, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(tile, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_event_bubble(tile, true);
	lv_obj_add_event_cb(tile, open_rom_cb, LV_EVENT_CLICKED, (void *)(intptr_t)index);
	tiles[index] = tile;

	lv_obj_t *art = lv_obj_create(tile);
	lv_obj_set_size(art, art_side_px, art_side_px);
	lv_obj_set_style_bg_color(art, theme()->surface_pressed, 0);
	lv_obj_set_style_bg_opa(art, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(art, 0, 0);
	lv_obj_set_style_radius(art, 10, 0);
	lv_obj_set_style_pad_all(art, 0, 0);
	lv_obj_set_scrollable(art, false);
	lv_obj_set_event_bubble(art, true);

	lv_obj_t *image = lv_image_create(art);
	lv_obj_set_size(image, art_side_px, art_side_px);
	lv_obj_center(image);
	lv_obj_set_event_bubble(image, true);
	art_images[index] = image;

	lv_obj_t *placeholder = lv_label_create(art);
	lv_label_set_text(placeholder, "GBA");
	lv_obj_set_style_text_font(placeholder, &font_ui_24, 0);
	lv_obj_add_style(placeholder, &theme_style_text_dim, 0);
	lv_obj_center(placeholder);
	lv_obj_set_event_bubble(placeholder, true);
	art_placeholders[index] = placeholder;

	lv_obj_t *name = lv_label_create(tile);
	lv_label_set_text(name, rom->name);
	lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
	lv_obj_set_width(name, lv_pct(100));
	lv_obj_set_height(name, 2 * lv_font_get_line_height(&font_ui_18));
	lv_obj_set_style_text_align(name, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(name, &font_ui_18, 0);
	lv_obj_add_style(name, &theme_style_text, 0);
	lv_obj_set_event_bubble(name, true);
}

static void rebuild_grid(bool preserve_scroll) {
	int32_t saved_scroll = preserve_scroll ? lv_obj_get_scroll_y(list_box) : 0;
	free_grid_data();
	lv_obj_clean(list_box);

	if (!rom_count || !roms) {
		lv_label_set_text(status_label, tr("gba_empty_note"));
		lv_obj_set_hidden(status_label, false);
		return;
	}

	tiles = calloc((size_t)rom_count, sizeof(*tiles));
	art_images = calloc((size_t)rom_count, sizeof(*art_images));
	art_placeholders = calloc((size_t)rom_count, sizeof(*art_placeholders));
	covers = calloc((size_t)rom_count, sizeof(*covers));
	cover_finished = calloc((size_t)rom_count, sizeof(*cover_finished));
	if (!tiles || !art_images || !art_placeholders || !covers || !cover_finished) {
		free_grid_data();
		lv_label_set_text(status_label, tr("gba_search_failed"));
		lv_obj_set_hidden(status_label, false);
		return;
	}

	lv_obj_set_hidden(status_label, true);
	lv_obj_update_layout(list_box);
	int available_w = lv_obj_get_content_width(list_box);
	if (available_w < 120) {
		available_w = 296;
	}
	int tile_w = (available_w - 10) / 2;
	art_side_px = tile_w - 24;
	if (art_side_px > ART_SIDE_MAX) {
		art_side_px = ART_SIDE_MAX;
	}
	if (art_side_px < 64) {
		art_side_px = 64;
	}
	int tile_h = art_side_px + 2 * lv_font_get_line_height(&font_ui_18) + 34;

	for (int i = 0; i < rom_count; i++) {
		make_tile(i, tile_w, tile_h);
	}

	if (preserve_scroll && saved_scroll > 0) {
		lv_obj_scroll_to_y(list_box, saved_scroll, LV_ANIM_OFF);
	}
}

static void art_timer_cb(lv_timer_t *timer) {
	(void)timer;
	if (lv_screen_active() != gbapage_screen || !roms || !cover_finished || !art_images) {
		return;
	}
	for (int slot = 0; slot < ART_SLOTS; slot++) {
		int index = slot_rom[slot];
		if (index < 0 || index >= rom_count || cover_finished[index]) {
			continue;
		}
		bool finished = false;
		cover_image_t image = {0};
		bool found = coverloader_take(COVERLOADER_GEARBOY_BASE + slot, &image, &finished);
		if (!finished) {
			continue;
		}
		cover_finished[index] = true;
		if (found) {
			covers[index] = image;
			lv_image_set_src(art_images[index], &covers[index].dsc);
			lv_obj_set_hidden(art_placeholders[index], true);
		}
	}
	int next_slot = 0;
	for (int i = 0; i < rom_count && next_slot < ART_SLOTS; i++) {
		if (cover_finished[i] || !roms[i].art_path[0]) {
			continue;
		}
		bool queued = false;
		for (int s = 0; s < ART_SLOTS; s++) {
			if (slot_rom[s] == i) {
				queued = true;
				break;
			}
		}
		if (queued) {
			continue;
		}
		while (next_slot < ART_SLOTS && slot_rom[next_slot] >= 0 && !cover_finished[slot_rom[next_slot]]) {
			next_slot++;
		}
		if (next_slot >= ART_SLOTS) {
			break;
		}
		slot_rom[next_slot] = i;
		coverloader_request_image(COVERLOADER_GEARBOY_BASE + next_slot, roms[i].art_path, art_side_px);
		next_slot++;
	}
}

static void scan_done_cb(void *user) {
	gba_scan_result_t *res = user;
	if (res->generation != scan_generation) {
		gbadb_free(res->list);
		free(res);
		return;
	}
	free_grid_data();
	gbadb_free(roms);
	roms = res->list;
	rom_count = res->count;
	scanning = false;
	if (!res->ok) {
		lv_label_set_text(status_label, tr("gba_search_failed"));
		lv_obj_set_hidden(status_label, false);
	} else {
		rebuild_grid(true);
	}
	free(res);
}

static void *scan_thread(void *arg) {
	uint32_t generation = (uint32_t)(uintptr_t)arg;
	gbarom_t *list = NULL;
	int count = 0;
	bool ok = gbadb_scan(&list, &count);
	gba_scan_result_t *res = malloc(sizeof(*res));
	if (!res) {
		gbadb_free(list);
		return NULL;
	}
	res->generation = generation;
	res->list = list;
	res->count = count;
	res->ok = ok;
	gui_post(scan_done_cb, res);
	return NULL;
}

static void start_scan(void) {
	if (scanning) {
		return;
	}
	scanning = true;
	scan_generation++;
	lv_label_set_text(status_label, tr("gba_looking_for_games"));
	lv_obj_set_hidden(status_label, false);
	pthread_t t;
	if (pthread_create(&t, NULL, scan_thread, (void *)(uintptr_t)scan_generation) != 0) {
		scanning = false;
		lv_label_set_text(status_label, tr("gba_search_failed"));
		return;
	}
	pthread_detach(t);
}

static void screen_loaded_cb(lv_event_t *e) {
	(void)e;
	if (art_timer) {
		lv_timer_resume(art_timer);
	}
	start_scan();
}

static void screen_unloaded_cb(lv_event_t *e) {
	(void)e;
	if (art_timer) {
		lv_timer_pause(art_timer);
	}
	release_art();
}

static void open_settings_cb(lv_event_t *e) {
	(void)e;
	switch_screen(gbasettings_screen);
}

void gbapage_init(gui_config_t *cfg) {
	for (int i = 0; i < ART_SLOTS; i++) {
		slot_rom[i] = -1;
	}
	coverloader_start();

	lv_obj_add_style(gbapage_screen, &theme_style_screen, 0);
	lv_obj_t *page_title = settingsrow_title(gbapage_screen, cfg, "gba");
	settingsrow_title_corner_slots(page_title, cfg, 1);

	lv_obj_t *button = lv_btn_create(gbapage_screen);
	settingsrow_place_corner_button(button, cfg, 0);
	lv_obj_set_style_bg_opa(button, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(button, 0, 0);
	lv_obj_set_style_shadow_width(button, 0, 0);
	lv_obj_set_style_pad_all(button, 0, 0);
	lv_obj_add_event_cb(button, open_settings_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *icon = lv_image_create(button);
	lv_image_set_src(icon, &icon_music_settings);
	lv_obj_add_style(icon, &theme_style_icon, 0);
	settingsrow_scale_corner_icon(icon, cfg);
	lv_obj_center(icon);

	int content_top = settingsrow_content_top(cfg);
	list_box = lv_obj_create(gbapage_screen);
	lv_obj_set_pos(list_box, cfg->padding, content_top);
	lv_obj_set_size(list_box, cfg->screen_width - 2 * cfg->padding, cfg->screen_height - content_top);
	lv_obj_set_style_bg_opa(list_box, 0, 0);
	lv_obj_set_style_border_width(list_box, 0, 0);
	lv_obj_set_style_radius(list_box, 0, 0);
	lv_obj_set_style_pad_all(list_box, 0, 0);
	lv_obj_set_style_pad_bottom(list_box, cfg->padding, 0);
	lv_obj_set_style_pad_row(list_box, 10, 0);
	lv_obj_set_style_pad_column(list_box, 10, 0);
	lv_obj_set_flex_flow(list_box, LV_FLEX_FLOW_ROW_WRAP);
	lv_obj_set_flex_align(list_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
	lv_obj_set_scroll_dir(list_box, LV_DIR_VER);
	switcher_mark_fresh_start(list_box);
	switcher_attach_back_gesture(list_box);

	status_label = lv_label_create(gbapage_screen);
	lv_label_set_text(status_label, "");
	lv_label_set_long_mode(status_label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(status_label, lv_pct(84));
	lv_obj_set_style_text_align(status_label, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_set_style_text_font(status_label, &font_ui_18, 0);
	lv_obj_add_style(status_label, &theme_style_text_dim, 0);
	lv_obj_center(status_label);

	lv_obj_add_event_cb(gbapage_screen, screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(gbapage_screen, screen_unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
	switcher_attach_back_gesture(gbapage_screen);
	art_timer = lv_timer_create(art_timer_cb, 250, NULL);
	lv_timer_pause(art_timer);
	power_pause_in_standby(art_timer);
}
