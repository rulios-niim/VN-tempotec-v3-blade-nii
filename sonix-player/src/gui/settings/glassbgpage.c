#include "glassbgpage.h"

#include <dirent.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "src/gui/board_profile.h"
#include "src/gui/fonts/fonts.h"
#include "src/gui/settings/appearance.h"
#include "src/gui/shell/confirm.h"
#include "src/gui/shell/glassbg.h"
#include "src/gui/shell/glasswallpaper.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/core/lang.h"
#include "src/system/core/utils.h"

lv_obj_t *glassbgpage_screen;
lv_obj_t *glassbg_crop_screen;

#define WP_PAGE_ROWS 24
#define WP_MAX_ENTRIES 1024
#define WP_THUMB_W 44
#define WP_THUMB_H 60
#define WP_MAX_THUMBS 64
#define CHECK_GREEN lv_color_make(46, 194, 126)

typedef struct {
	lv_obj_t *img;
	lv_image_dsc_t dsc;
	uint8_t *px;
	char full_path[1024];
} wp_thumb_t;

static wp_thumb_t wp_thumbs[WP_MAX_THUMBS];
static int wp_thumb_count;
static uint32_t wp_thumb_gen;
static bool wp_thumb_worker_running;

typedef struct {
	uint32_t gen;
	int slot;
	uint8_t *px;
} wp_thumb_result_t;

typedef struct {
	uint32_t gen;
	int start;
	int end;
	char paths[WP_PAGE_ROWS][1024];
} wp_thumb_batch_t;

typedef struct {
	char name[GLASSBG_NAME_MAX + 1];
	bool directory;
} wp_entry_t;

static int panel_w = 320, panel_h = 480;

// Full-card image browser state
static lv_obj_t *wp_container;
static lv_obj_t *wp_mode_btn;
static lv_obj_t *wp_mode_lbl;
static bool wp_gallery_mode = true;

// Swipe-Preview Gallery widgets & state
#define WP_GAL_MAX 128
static lv_obj_t *gal_root;
static lv_obj_t *gal_card;
static lv_obj_t *gal_img;
static lv_obj_t *gal_prev_btn;
static lv_obj_t *gal_next_btn;
static lv_obj_t *gal_meta_lbl;
static lv_obj_t *gal_hint_lbl;
static lv_obj_t *gal_apply_btn;
static lv_obj_t *gal_apply_lbl;
static lv_obj_t *gal_crop_btn;
static lv_obj_t *gal_crop_lbl;
static lv_obj_t *gal_del_btn;
static lv_obj_t *gal_del_lbl;
static lv_obj_t *gal_active_badge;
static int gal_prev_w = 180, gal_prev_h = 270;
static char gal_rels[WP_GAL_MAX][GLASSBG_PATH_MAX];
static char gal_names[WP_GAL_MAX][GLASSBG_NAME_MAX + 1];
static int gal_count;
static int gal_index;
static uint8_t *gal_px;
static lv_image_dsc_t gal_dsc;
static uint32_t gal_gen;
static bool gal_swipe_tracking;
static lv_point_t gal_swipe_start;

static lv_obj_t *wp_list;
static lv_obj_t *wp_browse_box;
static lv_obj_t *wp_path_label;
static lv_obj_t *wp_empty_label;
static lv_obj_t *wp_default_mark;
static lv_obj_t *wp_more_row;
static char wp_cur_dir[GLASSBG_PATH_MAX];
static wp_entry_t *wp_entries;
static int wp_entry_count;
static int wp_entry_cap;
static int wp_entry_built;

// Interactive Crop & Resize state
static lv_obj_t *crop_img;
static lv_obj_t *crop_hud_label;
static lv_obj_t *crop_zoom_slider;
static lv_obj_t *crop_cover_btn;
static lv_obj_t *crop_contain_btn;
static lv_obj_t *crop_cancel_btn;
static lv_obj_t *crop_save_btn;
static lv_obj_t *crop_reset_btn;

static uint8_t *crop_src_rgb;
static int crop_src_w, crop_src_h;
static uint8_t *crop_preview_px;
static lv_image_dsc_t crop_preview_dsc;
static char crop_pending_rel[GLASSBG_PATH_MAX];
static lv_obj_t *crop_save_return;
static lv_obj_t *crop_cancel_return;

static int edit_fit = GLASSBG_FIT_COVER;
static int edit_zoom = 100;
static int edit_pan_x = 0;
static int edit_pan_y = 0;
static bool crop_dragging;
static lv_point_t crop_drag_start;
static int crop_pan_start_x, crop_pan_start_y;
static uint32_t crop_last_render_ms;

static pthread_mutex_t decode_lock = PTHREAD_MUTEX_INITIALIZER;
static bool decode_busy;

static int clamp_int(int v, int lo, int hi) {
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}

static bool is_image_filename(const char *name) {
	if (!name || name[0] == '.') {
		return false;
	}
	const char *dot = strrchr(name, '.');
	if (!dot) {
		return false;
	}
	return strcasecmp(dot, ".jpg") == 0 || strcasecmp(dot, ".jpeg") == 0 ||
		   strcasecmp(dot, ".png") == 0;
}

// ---------------------------------------------------------------------------
// Interactive Crop & Resize screen (glassbg_crop_screen)
// ---------------------------------------------------------------------------

static void crop_free_buffers(void) {
	free(crop_src_rgb);
	crop_src_rgb = NULL;
	crop_src_w = 0;
	crop_src_h = 0;
	free(crop_preview_px);
	crop_preview_px = NULL;
}

static void crop_repaint_preview(bool high_quality) {
	if (!crop_src_rgb || !crop_preview_px || !crop_img) {
		return;
	}
	glassbg_render_rgb565(crop_src_rgb, crop_src_w, crop_src_h, crop_preview_px, panel_w, panel_h,
						  edit_fit, edit_zoom, edit_pan_x, edit_pan_y, high_quality);
	lv_obj_invalidate(crop_img);

	if (crop_hud_label) {
		char hud[64];
		snprintf(hud, sizeof(hud), "%s \xC2\xB7 %d%%",
				 tr(edit_fit == GLASSBG_FIT_COVER ? "homescreen_fit_cover" : "homescreen_fit_contain"), edit_zoom);
		lv_label_set_text(crop_hud_label, hud);
	}
	if (crop_zoom_slider) {
		lv_slider_set_value(crop_zoom_slider, edit_zoom, LV_ANIM_OFF);
	}
	if (crop_cover_btn) {
		lv_obj_set_style_bg_color(crop_cover_btn, edit_fit == GLASSBG_FIT_COVER ? theme()->accent : lv_color_make(40, 44, 60), 0);
		lv_label_set_text(lv_obj_get_child(crop_cover_btn, 0), tr("homescreen_fit_cover"));
	}
	if (crop_contain_btn) {
		lv_obj_set_style_bg_color(crop_contain_btn, edit_fit == GLASSBG_FIT_CONTAIN ? theme()->accent : lv_color_make(40, 44, 60), 0);
		lv_label_set_text(lv_obj_get_child(crop_contain_btn, 0), tr("homescreen_fit_contain"));
	}
	if (crop_cancel_btn) {
		lv_label_set_text(lv_obj_get_child(crop_cancel_btn, 0), tr("cancel"));
	}
	if (crop_save_btn) {
		lv_obj_set_style_bg_color(crop_save_btn, theme()->accent, 0);
		lv_label_set_text(lv_obj_get_child(crop_save_btn, 0), tr("homescreen_save"));
	}
	if (crop_reset_btn) {
		lv_label_set_text(lv_obj_get_child(crop_reset_btn, 0), tr("reset"));
	}
}

static void crop_drag_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;

	if (code == LV_EVENT_PRESSED) {
		lv_indev_get_point(indev, &crop_drag_start);
		crop_pan_start_x = edit_pan_x;
		crop_pan_start_y = edit_pan_y;
		crop_dragging = true;
		crop_last_render_ms = 0;
		return;
	}
	if (!crop_dragging) return;

	lv_point_t pt;
	lv_indev_get_point(indev, &pt);
	if (code == LV_EVENT_PRESSING) {
		uint32_t now = lv_tick_get();
		if (now - crop_last_render_ms < 45) return;
		crop_last_render_ms = now;
		int dx = pt.x - crop_drag_start.x;
		int dy = pt.y - crop_drag_start.y;
		edit_pan_x = clamp_int(crop_pan_start_x + (dx * 150) / panel_w, -100, 100);
		edit_pan_y = clamp_int(crop_pan_start_y + (dy * 150) / panel_h, -100, 100);
		crop_repaint_preview(false);
		return;
	}
	if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
		crop_dragging = false;
		crop_repaint_preview(true);
	}
}

static void crop_zoom_slider_cb(lv_event_t *e) {
	(void)e;
	edit_zoom = clamp_int((int)lv_slider_get_value(crop_zoom_slider), 100, 300);
	crop_repaint_preview(false);
}

static void crop_zoom_released_cb(lv_event_t *e) {
	(void)e;
	crop_repaint_preview(true);
}

static void crop_zoom_step_cb(lv_event_t *e) {
	int delta = (int)(intptr_t)lv_event_get_user_data(e);
	edit_zoom = clamp_int(edit_zoom + delta, 100, 300);
	crop_repaint_preview(true);
}

static void crop_fit_cb(lv_event_t *e) {
	edit_fit = (int)(intptr_t)lv_event_get_user_data(e);
	crop_repaint_preview(true);
}

static void crop_reset_cb(lv_event_t *e) {
	(void)e;
	edit_fit = GLASSBG_FIT_COVER;
	edit_zoom = 100;
	edit_pan_x = 0;
	edit_pan_y = 0;
	crop_repaint_preview(true);
}

static void crop_cancel_cb(lv_event_t *e) {
	(void)e;
	crop_free_buffers();
	switch_screen_return_to(crop_cancel_return ? crop_cancel_return : appearance_screen);
}

static void crop_save_cb(lv_event_t *e) {
	(void)e;
	lv_obj_t *ret = crop_save_return ? crop_save_return : appearance_screen;
	if (!crop_src_rgb) {
		switch_screen_return_to(ret);
		return;
	}

	bool unmodified_default = (!crop_pending_rel[0] && edit_fit == GLASSBG_FIT_COVER &&
							   edit_zoom == 100 && edit_pan_x == 0 && edit_pan_y == 0);
	if (unmodified_default) {
		glassbg_install_cropped(NULL, 0, 0, "", edit_fit, edit_zoom, edit_pan_x, edit_pan_y);
	} else {
		uint8_t *final_px = malloc((size_t)panel_w * (size_t)panel_h * 2);
		if (final_px) {
			glassbg_render_rgb565(crop_src_rgb, crop_src_w, crop_src_h, final_px, panel_w, panel_h,
								  edit_fit, edit_zoom, edit_pan_x, edit_pan_y, true);
			glassbg_install_cropped(final_px, panel_w, panel_h, crop_pending_rel,
									edit_fit, edit_zoom, edit_pan_x, edit_pan_y);
		}
	}
	crop_free_buffers();
	toast_success("homescreen_saved");
	switch_screen_return_to(ret);
}

typedef struct {
	char rel[GLASSBG_PATH_MAX];
	bool reset_crop;
	lv_obj_t *save_return;
	lv_obj_t *cancel_return;
	uint8_t *rgb;
	int sw;
	int sh;
} crop_open_job_t;

static void crop_open_done_cb(void *arg) {
	crop_open_job_t *j = (crop_open_job_t *)arg;
	toast_busy_end();
	pthread_mutex_lock(&decode_lock);
	decode_busy = false;
	pthread_mutex_unlock(&decode_lock);

	if (!j->rgb || j->sw <= 0 || j->sh <= 0) {
		free(j->rgb);
		free(j);
		toast_error("glassbg_failed");
		return;
	}

	crop_free_buffers();
	crop_src_rgb = j->rgb;
	crop_src_w = j->sw;
	crop_src_h = j->sh;
	snprintf(crop_pending_rel, sizeof(crop_pending_rel), "%s", j->rel);
	crop_save_return = j->save_return;
	crop_cancel_return = j->cancel_return;

	if (j->reset_crop) {
		edit_fit = GLASSBG_FIT_COVER;
		edit_zoom = 100;
		edit_pan_x = 0;
		edit_pan_y = 0;
	} else {
		glassbg_get_crop(&edit_fit, &edit_zoom, &edit_pan_x, &edit_pan_y);
	}

	crop_preview_px = malloc((size_t)panel_w * (size_t)panel_h * 2);
	if (!crop_preview_px) {
		crop_free_buffers();
		free(j);
		toast_error("out_of_memory");
		return;
	}
	memset(&crop_preview_dsc, 0, sizeof(crop_preview_dsc));
	crop_preview_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
	crop_preview_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
	crop_preview_dsc.header.w = (uint32_t)panel_w;
	crop_preview_dsc.header.h = (uint32_t)panel_h;
	crop_preview_dsc.header.stride = (uint32_t)(panel_w * 2);
	crop_preview_dsc.data_size = (size_t)panel_w * (size_t)panel_h * 2;
	crop_preview_dsc.data = crop_preview_px;
	lv_image_set_src(crop_img, &crop_preview_dsc);

	crop_repaint_preview(true);
	free(j);
	switch_screen(glassbg_crop_screen);
}

static void *crop_open_thread(void *arg) {
	crop_open_job_t *j = (crop_open_job_t *)arg;
	thread_be_background("glassbg crop decode");
	const char *root = glassbg_card_root();
	if (j->rel[0] && root[0]) {
		char full[1024];
		snprintf(full, sizeof(full), "%s/%s", root, j->rel);
		struct stat st;
		if (stat(full, &st) != 0 && !strchr(j->rel, '/')) {
			snprintf(full, sizeof(full), "%s/Wallpaper/%s", root, j->rel);
		}
		j->rgb = glassbg_decode_rgb(full, panel_w, panel_h, &j->sw, &j->sh);
	} else {
		j->rgb = glassbg_default_to_rgb(&j->sw, &j->sh);
	}
	if (!gui_post(crop_open_done_cb, j)) {
		pthread_mutex_lock(&decode_lock);
		decode_busy = false;
		pthread_mutex_unlock(&decode_lock);
		free(j->rgb);
		free(j);
	}
	return NULL;
}

static void crop_open_async(const char *rel_path, bool reset_crop, lv_obj_t *save_ret, lv_obj_t *cancel_ret) {
	pthread_mutex_lock(&decode_lock);
	if (decode_busy) {
		pthread_mutex_unlock(&decode_lock);
		return;
	}
	decode_busy = true;
	pthread_mutex_unlock(&decode_lock);

	crop_open_job_t *j = calloc(1, sizeof(*j));
	if (!j) {
		pthread_mutex_lock(&decode_lock);
		decode_busy = false;
		pthread_mutex_unlock(&decode_lock);
		return;
	}
	snprintf(j->rel, sizeof(j->rel), "%s", rel_path ? rel_path : "");
	j->reset_crop = reset_crop;
	j->save_return = save_ret;
	j->cancel_return = cancel_ret;
	toast_busy("glassbg_working");

	pthread_t t;
	if (pthread_create(&t, NULL, crop_open_thread, j) == 0) {
		pthread_detach(t);
	} else {
		toast_busy_end();
		pthread_mutex_lock(&decode_lock);
		decode_busy = false;
		pthread_mutex_unlock(&decode_lock);
		free(j);
	}
}

void glassbgpage_open_crop(lv_obj_t *return_screen) {
	lv_obj_t *ret = return_screen ? return_screen : appearance_screen;
	crop_open_async(glassbg_current_path(), false, ret, ret);
}

// ---------------------------------------------------------------------------
// Full-card Wallpaper File Browser (glassbgpage_screen)
// ---------------------------------------------------------------------------

static int wp_entry_cmp(const void *a, const void *b) {
	const wp_entry_t *x = (const wp_entry_t *)a;
	const wp_entry_t *y = (const wp_entry_t *)b;
	if (x->directory != y->directory) {
		return x->directory ? -1 : 1;
	}
	int cmp = strcasecmp(x->name, y->name);
	return cmp ? cmp : strcmp(x->name, y->name);
}

static void wp_rebuild_list(void);

static void wp_row_cb(lv_event_t *e) {
	if (switcher_back_drag_active()) return;
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (idx < 0 || idx >= wp_entry_count) return;

	char next[GLASSBG_PATH_MAX];
	int n = wp_cur_dir[0] ? snprintf(next, sizeof(next), "%s/%s", wp_cur_dir, wp_entries[idx].name)
						  : snprintf(next, sizeof(next), "%s", wp_entries[idx].name);
	if (n < 0 || (size_t)n >= sizeof(next)) return;

	if (wp_entries[idx].directory) {
		snprintf(wp_cur_dir, sizeof(wp_cur_dir), "%s", next);
		wp_rebuild_list();
		return;
	}
	// Open interactive Crop & Resize: Save returns to Appearance, Cancel returns to picker.
	crop_open_async(next, true, appearance_screen, glassbgpage_screen);
}

static void wp_thumbs_clear(void) {
	wp_thumb_gen++;
	for (int i = 0; i < wp_thumb_count; i++) {
		free(wp_thumbs[i].px);
		wp_thumbs[i].px = NULL;
		wp_thumbs[i].img = NULL;
	}
	wp_thumb_count = 0;
}

static void wp_thumb_apply_cb(void *arg) {
	wp_thumb_result_t *res = (wp_thumb_result_t *)arg;
	if (!res) return;
	if (res->gen != wp_thumb_gen || res->slot < 0 || res->slot >= wp_thumb_count || !wp_thumbs[res->slot].img) {
		free(res->px);
		free(res);
		return;
	}
	wp_thumb_t *t = &wp_thumbs[res->slot];
	free(t->px);
	t->px = res->px;
	memset(&t->dsc, 0, sizeof(t->dsc));
	t->dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
	t->dsc.header.cf = LV_COLOR_FORMAT_RGB565;
	t->dsc.header.w = WP_THUMB_W;
	t->dsc.header.h = WP_THUMB_H;
	t->dsc.header.stride = WP_THUMB_W * 2;
	t->dsc.data_size = (size_t)WP_THUMB_W * WP_THUMB_H * 2;
	t->dsc.data = t->px;
	lv_image_set_src(t->img, &t->dsc);
	lv_obj_invalidate(t->img);
	free(res);
}

static void *wp_thumb_worker(void *arg) {
	wp_thumb_batch_t *batch = (wp_thumb_batch_t *)arg;
	thread_be_background("glassbg thumb");
	for (int i = batch->start; i < batch->end; i++) {
		if (batch->gen != wp_thumb_gen) break;
		int idx = i - batch->start;
		if (!batch->paths[idx][0]) continue;
		int sw = 0, sh = 0;
		uint8_t *rgb = glassbg_decode_rgb(batch->paths[idx], WP_THUMB_W, WP_THUMB_H, &sw, &sh);
		if (!rgb || sw <= 0 || sh <= 0) {
			free(rgb);
			continue;
		}
		uint8_t *px = malloc((size_t)WP_THUMB_W * WP_THUMB_H * 2);
		if (!px) {
			free(rgb);
			continue;
		}
		glassbg_render_rgb565(rgb, sw, sh, px, WP_THUMB_W, WP_THUMB_H, GLASSBG_FIT_COVER, 100, 0, 0, false);
		free(rgb);
		wp_thumb_result_t *res = malloc(sizeof(*res));
		if (!res || !gui_post(wp_thumb_apply_cb, res)) {
			free(px);
			free(res);
			continue;
		}
		res->gen = batch->gen;
		res->slot = i;
		res->px = px;
	}
	free(batch);
	wp_thumb_worker_running = false;
	return NULL;
}

static void wp_more_cb(lv_event_t *e) {
	(void)e;
	if (wp_more_row) {
		lv_obj_delete(wp_more_row);
		wp_more_row = NULL;
	}
	const char *root = glassbg_card_root();
	const char *cur_wp = glassbg_current_path();
	int end = wp_entry_built + WP_PAGE_ROWS;
	if (end > wp_entry_count) end = wp_entry_count;

	int batch_start = wp_thumb_count;
	wp_thumb_batch_t *batch = calloc(1, sizeof(*batch));
	if (batch) {
		batch->gen = wp_thumb_gen;
		batch->start = batch_start;
	}
	int queued = 0;

	for (int i = wp_entry_built; i < end; i++) {
		if (wp_entries[i].directory) {
			lv_obj_t *row = settingsrow_action(wp_list, wp_entries[i].name, wp_row_cb, (void *)(intptr_t)i);
			settingsrow_name_lines(row, 2);
			lv_label_set_text(settingsrow_name_label(row), wp_entries[i].name);
			lv_obj_set_style_text_color(settingsrow_name_label(row), theme()->accent, 0);
			continue;
		}

		// Image card with thumbnail preview
		lv_obj_t *card = lv_btn_create(wp_list);
		lv_obj_set_size(card, lv_pct(100), WP_THUMB_H + 12);
		lv_obj_add_style(card, &theme_style_card, 0);
		lv_obj_add_style(card, &theme_style_card_pressed, LV_STATE_PRESSED);
		lv_obj_set_style_radius(card, 10, 0);
		lv_obj_set_style_border_width(card, 0, 0);
		lv_obj_set_style_shadow_width(card, 0, 0);
		lv_obj_set_style_pad_all(card, 6, 0);
		lv_obj_set_style_pad_gap(card, 10, 0);
		lv_obj_set_scrollable(card, false);
		lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
		lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
		lv_obj_add_event_cb(card, wp_row_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *thumb_box = lv_obj_create(card);
		lv_obj_remove_style_all(thumb_box);
		lv_obj_set_size(thumb_box, WP_THUMB_W, WP_THUMB_H);
		lv_obj_set_style_bg_color(thumb_box, lv_color_make(24, 28, 38), 0);
		lv_obj_set_style_bg_opa(thumb_box, LV_OPA_COVER, 0);
		lv_obj_set_style_radius(thumb_box, 6, 0);
		lv_obj_set_style_clip_corner(thumb_box, true, 0);
		lv_obj_set_scrollable(thumb_box, false);
		lv_obj_set_clickable(thumb_box, false);

		lv_obj_t *timg = lv_image_create(thumb_box);
		lv_obj_set_size(timg, WP_THUMB_W, WP_THUMB_H);
		lv_obj_center(timg);
		lv_obj_set_clickable(timg, false);

		lv_obj_t *lbl = lv_label_create(card);
		lv_label_set_text(lbl, wp_entries[i].name);
		lv_obj_add_style(lbl, &theme_style_text, 0);
		lv_obj_set_style_text_font(lbl, &font_ui_16, 0);
		lv_label_set_long_mode(lbl, LV_LABEL_LONG_DOT);
		lv_obj_set_flex_grow(lbl, 1);

		char rel[GLASSBG_PATH_MAX];
		if (wp_cur_dir[0]) snprintf(rel, sizeof(rel), "%s/%s", wp_cur_dir, wp_entries[i].name);
		else snprintf(rel, sizeof(rel), "%s", wp_entries[i].name);
		if (cur_wp[0] && strcmp(cur_wp, rel) == 0) {
			lv_obj_t *chk = lv_image_create(card);
			lv_image_set_src(chk, &icon_check);
			lv_obj_set_style_image_recolor(chk, CHECK_GREEN, 0);
			lv_obj_set_style_image_recolor_opa(chk, LV_OPA_COVER, 0);
			lv_obj_set_clickable(chk, false);
		}

		if (wp_thumb_count < WP_MAX_THUMBS && root[0] && batch && queued < WP_PAGE_ROWS) {
			wp_thumb_t *t = &wp_thumbs[wp_thumb_count];
			memset(t, 0, sizeof(*t));
			t->img = timg;
			snprintf(t->full_path, sizeof(t->full_path), "%s/%s", root, rel);
			snprintf(batch->paths[wp_thumb_count - batch_start], sizeof(batch->paths[0]), "%s", t->full_path);
			wp_thumb_count++;
			queued++;
		}
	}
	wp_entry_built = end;

	if (batch && queued > 0 && !wp_thumb_worker_running) {
		batch->end = wp_thumb_count;
		wp_thumb_worker_running = true;
		pthread_t th;
		if (pthread_create(&th, NULL, wp_thumb_worker, batch) == 0) {
			pthread_detach(th);
		} else {
			wp_thumb_worker_running = false;
			free(batch);
		}
	} else {
		free(batch);
	}

	if (wp_entry_built < wp_entry_count) {
		wp_more_row = settingsrow_action(wp_list, "power_sound_more", wp_more_cb, NULL);
	}
}

static void wp_read_dir(void) {
	free(wp_entries);
	wp_entries = NULL;
	wp_entry_count = wp_entry_cap = wp_entry_built = 0;
	const char *root = glassbg_card_root();
	if (!root[0]) return;

	char full[1024];
	if (wp_cur_dir[0]) {
		snprintf(full, sizeof(full), "%s/%s", root, wp_cur_dir);
	} else {
		snprintf(full, sizeof(full), "%s", root);
	}

	DIR *d = opendir(full);
	if (!d) return;
	struct dirent *de;
	while ((de = readdir(d)) != NULL) {
		if (de->d_name[0] == '.' || strlen(de->d_name) >= sizeof(wp_entries[0].name)) continue;
		char item[1280];
		snprintf(item, sizeof(item), "%s/%s", full, de->d_name);
		struct stat st;
		if (stat(item, &st) != 0) continue;
		bool is_dir = S_ISDIR(st.st_mode);
		if (!is_dir && (!S_ISREG(st.st_mode) || !is_image_filename(de->d_name))) continue;
		if (wp_entry_count >= WP_MAX_ENTRIES) break;
		if (wp_entry_count == wp_entry_cap) {
			int cap = wp_entry_cap ? wp_entry_cap * 2 : 32;
			if (cap > WP_MAX_ENTRIES) cap = WP_MAX_ENTRIES;
			wp_entry_t *grown = realloc(wp_entries, (size_t)cap * sizeof(*wp_entries));
			if (!grown) break;
			wp_entries = grown;
			wp_entry_cap = cap;
		}
		snprintf(wp_entries[wp_entry_count].name, sizeof(wp_entries[0].name), "%s", de->d_name);
		wp_entries[wp_entry_count++].directory = is_dir;
	}
	closedir(d);
	if (wp_entry_count > 1) {
		qsort(wp_entries, (size_t)wp_entry_count, sizeof(*wp_entries), wp_entry_cmp);
	}
}

static void wp_paint_default_mark(void) {
	if (wp_default_mark) {
		lv_obj_set_hidden(wp_default_mark, glassbg_current_path()[0] != '\0');
	}
}

static void wp_rebuild_list(void) {
	if (!wp_list) return;
	wp_thumbs_clear();
	lv_obj_clean(wp_list);
	wp_more_row = NULL;
	wp_read_dir();
	wp_paint_default_mark();

	if (wp_path_label) {
		char disp[GLASSBG_PATH_MAX + 4];
		snprintf(disp, sizeof(disp), "/%s", wp_cur_dir);
		lv_label_set_text(wp_path_label, disp);
	}
	if (wp_empty_label) {
		if (wp_entry_count > 0) {
			lv_obj_set_hidden(wp_empty_label, true);
		} else {
			const char *root = glassbg_card_root();
			lv_label_set_text(wp_empty_label, tr(root[0] ? "homescreen_wp_empty" : "glassbg_no_card"));
			lv_obj_set_hidden(wp_empty_label, false);
		}
	}
	wp_more_cb(NULL);
}

static bool wp_go_up(void) {
	if (!wp_cur_dir[0]) return false;
	char *slash = strrchr(wp_cur_dir, '/');
	if (slash) *slash = '\0';
	else wp_cur_dir[0] = '\0';
	wp_rebuild_list();
	return true;
}

static bool wp_can_go_up(void) {
	return wp_cur_dir[0] != '\0';
}

static void wp_default_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	glassbg_reset();
	wp_paint_default_mark();
	toast_success("glassbg_done");
	switch_screen_return_to(appearance_screen);
}

static void wp_root_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	wp_cur_dir[0] = '\0';
	wp_rebuild_list();
}

// ---------------------------------------------------------------------------
// Swipe-Preview Gallery (default mode inside glassbgpage_screen)
// ---------------------------------------------------------------------------

typedef struct {
	uint32_t gen;
	uint8_t *px;
	int w;
	int h;
	char full_path[1024];
	bool is_default;
} gal_job_t;

static void gal_refresh_meta(void) {
	if (!gal_meta_lbl) return;
	if (gal_count <= 0) {
		lv_label_set_text(gal_meta_lbl, tr("glassbg_default"));
		return;
	}
	if (gal_index < 0) gal_index = 0;
	if (gal_index >= gal_count) gal_index = gal_count - 1;

	const char *cur = glassbg_current_path();
	const char *rel = gal_rels[gal_index];
	bool is_active = (!rel[0] && (!cur || !cur[0])) || (rel[0] && cur && strcmp(cur, rel) == 0);

	char buf[320];
	snprintf(buf, sizeof(buf), "%d / %d \xC2\xB7 %s", gal_index + 1, gal_count,
			 gal_index == 0 ? tr("glassbg_default") : gal_names[gal_index]);
	lv_label_set_text(gal_meta_lbl, buf);
	if (gal_active_badge) lv_obj_set_hidden(gal_active_badge, !is_active);
	if (gal_del_btn) lv_obj_set_hidden(gal_del_btn, gal_index == 0);
	if (gal_hint_lbl) lv_label_set_text(gal_hint_lbl, tr("glassbg_swipe_hint"));
	if (gal_apply_lbl) lv_label_set_text(gal_apply_lbl, tr("glassbg_apply"));
	if (gal_crop_lbl) lv_label_set_text(gal_crop_lbl, tr("glassbg_crop"));
	if (gal_del_lbl) lv_label_set_text(gal_del_lbl, tr("delete"));
	if (gal_apply_btn) lv_obj_set_style_bg_color(gal_apply_btn, theme()->accent, 0);
	if (wp_mode_lbl) {
		lv_label_set_text(wp_mode_lbl, tr(wp_gallery_mode ? "glassbg_browse_sd" : "glassbg_gallery"));
	}
}

static void gal_decode_done_cb(void *arg) {
	gal_job_t *j = (gal_job_t *)arg;
	if (!j) return;
	if (j->gen != gal_gen || !gal_img || !j->px) {
		free(j->px);
		free(j);
		return;
	}
	free(gal_px);
	gal_px = j->px;
	memset(&gal_dsc, 0, sizeof(gal_dsc));
	gal_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
	gal_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
	gal_dsc.header.w = (uint32_t)j->w;
	gal_dsc.header.h = (uint32_t)j->h;
	gal_dsc.header.stride = (uint32_t)(j->w * 2);
	gal_dsc.data_size = (size_t)j->w * (size_t)j->h * 2;
	gal_dsc.data = gal_px;
	lv_image_set_src(gal_img, &gal_dsc);
	lv_obj_invalidate(gal_img);
	free(j);
}

static void *gal_decode_worker(void *arg) {
	gal_job_t *j = (gal_job_t *)arg;
	thread_be_background("glassbg gallery");
	int sw = 0, sh = 0;
	uint8_t *rgb = j->is_default
					   ? glassbg_default_to_rgb(&sw, &sh)
					   : glassbg_decode_rgb(j->full_path, j->w, j->h, &sw, &sh);
	if (rgb && sw > 0 && sh > 0 && j->gen == gal_gen) {
		uint8_t *px = malloc((size_t)j->w * (size_t)j->h * 2);
		if (px) {
			glassbg_render_rgb565(rgb, sw, sh, px, j->w, j->h, GLASSBG_FIT_COVER, 100, 0, 0, true);
			j->px = px;
		}
	}
	free(rgb);
	if (!j->px || !gui_post(gal_decode_done_cb, j)) {
		free(j->px);
		free(j);
	}
	return NULL;
}

static void gal_load_current_preview(void) {
	gal_refresh_meta();
	if (!gal_img || gal_count <= 0) return;
	gal_gen++;

	gal_job_t *j = calloc(1, sizeof(*j));
	if (!j) return;
	j->gen = gal_gen;
	j->w = gal_prev_w;
	j->h = gal_prev_h;
	if (gal_index == 0 || !gal_rels[gal_index][0]) {
		j->is_default = true;
	} else {
		const char *root = glassbg_card_root();
		if (!root[0]) {
			free(j);
			return;
		}
		snprintf(j->full_path, sizeof(j->full_path), "%s/%s", root, gal_rels[gal_index]);
	}
	pthread_t th;
	if (pthread_create(&th, NULL, gal_decode_worker, j) == 0) {
		pthread_detach(th);
	} else {
		free(j);
	}
}

static void gal_scan_wallpapers(void) {
	gal_count = 0;
	gal_rels[0][0] = '\0';
	snprintf(gal_names[0], sizeof(gal_names[0]), "%s", "Default");
	gal_count = 1;

	char names[WP_GAL_MAX - 1][GLASSBG_NAME_MAX + 1];
	int n = glassbg_list(names, WP_GAL_MAX - 1);
	for (int i = 0; i < n && gal_count < WP_GAL_MAX; i++) {
		snprintf(gal_rels[gal_count], sizeof(gal_rels[0]), "bg/%s", names[i]);
		snprintf(gal_names[gal_count], sizeof(gal_names[0]), "%s", names[i]);
		gal_count++;
	}

	const char *cur = glassbg_current_path();
	gal_index = 0;
	if (cur && cur[0]) {
		for (int i = 1; i < gal_count; i++) {
			if (strcmp(gal_rels[i], cur) == 0) {
				gal_index = i;
				break;
			}
		}
	}
}

static void gal_step(int delta) {
	if (gal_count <= 1) return;
	gal_index = (gal_index + delta + gal_count) % gal_count;
	gal_load_current_preview();
}

static void gal_prev_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	gal_step(-1);
}

static void gal_next_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	gal_step(1);
}

static void gal_swipe_cb(lv_event_t *e) {
	lv_event_code_t code = lv_event_get_code(e);
	lv_indev_t *indev = lv_indev_active();
	if (!indev) return;
	if (code == LV_EVENT_PRESSED) {
		lv_indev_get_point(indev, &gal_swipe_start);
		gal_swipe_tracking = true;
	} else if (code == LV_EVENT_RELEASED && gal_swipe_tracking) {
		gal_swipe_tracking = false;
		lv_point_t pt;
		lv_indev_get_point(indev, &pt);
		int dx = pt.x - gal_swipe_start.x;
		int dy = pt.y - gal_swipe_start.y;
		if (LV_ABS(dx) > 36 && LV_ABS(dx) > LV_ABS(dy)) {
			gal_step(dx < 0 ? 1 : -1);
		}
	} else if (code == LV_EVENT_PRESS_LOST) {
		gal_swipe_tracking = false;
	}
}

static void gal_apply_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active() || gal_count <= 0) return;
	if (gal_index == 0) {
		glassbg_reset();
		gal_refresh_meta();
		toast_success("glassbg_applied");
		return;
	}
	if (glassbg_apply_rel_path(gal_rels[gal_index])) {
		gal_refresh_meta();
		toast_success("glassbg_applied");
	} else {
		toast_error("glassbg_failed");
	}
}

static void gal_crop_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active() || gal_count <= 0) return;
	const char *rel = gal_index == 0 ? "" : gal_rels[gal_index];
	crop_open_async(rel, gal_index != 0, glassbgpage_screen, glassbgpage_screen);
}

static void gal_delete_confirmed(void *user) {
	(void)user;
	if (gal_index <= 0 || gal_index >= gal_count) return;
	const char *root = glassbg_card_root();
	if (!root[0]) return;
	char rel[GLASSBG_PATH_MAX];
	snprintf(rel, sizeof(rel), "%s", gal_rels[gal_index]);
	char full[1024];
	snprintf(full, sizeof(full), "%s/%s", root, rel);
	if (remove(full) == 0) {
		const char *cur = glassbg_current_path();
		if (cur && strcmp(cur, rel) == 0) {
			glassbg_reset();
		}
		toast_success("glassbg_deleted");
		gal_scan_wallpapers();
		if (gal_index >= gal_count) gal_index = gal_count - 1;
		gal_load_current_preview();
	} else {
		toast_error("glassbg_failed");
	}
}

static void gal_delete_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active() || gal_index <= 0 || gal_index >= gal_count) return;
	confirm_show(tr("delete"), tr("glassbg_delete_confirm"), tr("delete"), gal_delete_confirmed, NULL);
}

static void wp_sync_mode_ui(void) {
	if (gal_root) lv_obj_set_hidden(gal_root, !wp_gallery_mode);
	if (wp_browse_box) lv_obj_set_hidden(wp_browse_box, wp_gallery_mode);
	if (wp_mode_lbl) {
		lv_label_set_text(wp_mode_lbl, tr(wp_gallery_mode ? "glassbg_browse_sd" : "glassbg_gallery"));
	}
}

static void wp_toggle_mode_cb(lv_event_t *e) {
	(void)e;
	if (switcher_back_drag_active()) return;
	wp_gallery_mode = !wp_gallery_mode;
	wp_sync_mode_ui();
	if (wp_gallery_mode) {
		gal_scan_wallpapers();
		gal_load_current_preview();
	} else {
		wp_rebuild_list();
	}
}

static void wp_screen_loaded_cb(lv_event_t *e) {
	(void)e;
	const char *root = glassbg_card_root();
	const char *cur = glassbg_current_path();
	wp_cur_dir[0] = '\0';

	if (cur[0] && root[0]) {
		char tmp[GLASSBG_PATH_MAX];
		snprintf(tmp, sizeof(tmp), "%s", cur);
		char *slash = strrchr(tmp, '/');
		if (slash) {
			*slash = '\0';
			char full[1024];
			snprintf(full, sizeof(full), "%s/%s", root, tmp);
			struct stat st;
			if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
				snprintf(wp_cur_dir, sizeof(wp_cur_dir), "%s", tmp);
			}
		}
	}
	if (!wp_cur_dir[0] && root[0]) {
		char full[1024];
		struct stat st;
		snprintf(full, sizeof(full), "%s/bg", root);
		if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
			snprintf(wp_cur_dir, sizeof(wp_cur_dir), "bg");
		} else {
			snprintf(full, sizeof(full), "%s/Wallpaper", root);
			if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
				snprintf(wp_cur_dir, sizeof(wp_cur_dir), "Wallpaper");
			}
		}
	}
	wp_sync_mode_ui();
	if (wp_gallery_mode) {
		gal_scan_wallpapers();
		gal_load_current_preview();
	} else {
		wp_rebuild_list();
	}
}

// ---------------------------------------------------------------------------
// Screen builders
// ---------------------------------------------------------------------------

static lv_obj_t *crop_make_btn(lv_obj_t *parent, const char *text, lv_color_t bg, lv_event_cb_t cb, void *user) {
	lv_obj_t *btn = lv_btn_create(parent);
	lv_obj_remove_style_all(btn);
	lv_obj_set_height(btn, 28);
	lv_obj_set_style_bg_color(btn, bg, 0);
	lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
	lv_obj_set_style_radius(btn, 7, 0);
	lv_obj_set_style_pad_hor(btn, 8, 0);
	lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user);

	lv_obj_t *lbl = lv_label_create(btn);
	lv_label_set_text(lbl, text);
	lv_obj_set_style_text_font(lbl, &font_ui_14, 0);
	lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
	lv_obj_center(lbl);
	return btn;
}

static void build_crop_screen(gui_config_t *cfg) {
	lv_obj_set_style_bg_color(glassbg_crop_screen, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(glassbg_crop_screen, LV_OPA_COVER, 0);
	lv_obj_set_scrollable(glassbg_crop_screen, false);

	crop_img = lv_image_create(glassbg_crop_screen);
	lv_obj_set_pos(crop_img, 0, 0);
	lv_obj_set_size(crop_img, cfg->screen_width, cfg->screen_height);
	lv_obj_set_clickable(crop_img, true);
	lv_obj_add_event_cb(crop_img, crop_drag_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(crop_img, crop_drag_cb, LV_EVENT_PRESSING, NULL);
	lv_obj_add_event_cb(crop_img, crop_drag_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(crop_img, crop_drag_cb, LV_EVENT_PRESS_LOST, NULL);

	for (int i = 1; i <= 2; i++) {
		lv_obj_t *v = lv_obj_create(glassbg_crop_screen);
		lv_obj_remove_style_all(v);
		lv_obj_set_pos(v, (int32_t)(cfg->screen_width * (uint32_t)i / 3), 0);
		lv_obj_set_size(v, 1, cfg->screen_height);
		lv_obj_set_style_bg_color(v, lv_color_white(), 0);
		lv_obj_set_style_bg_opa(v, LV_OPA_30, 0);
		lv_obj_set_clickable(v, false);

		lv_obj_t *h = lv_obj_create(glassbg_crop_screen);
		lv_obj_remove_style_all(h);
		lv_obj_set_pos(h, 0, (int32_t)(cfg->screen_height * (uint32_t)i / 3));
		lv_obj_set_size(h, cfg->screen_width, 1);
		lv_obj_set_style_bg_color(h, lv_color_white(), 0);
		lv_obj_set_style_bg_opa(h, LV_OPA_30, 0);
		lv_obj_set_clickable(h, false);
	}

	lv_obj_t *top_bar = lv_obj_create(glassbg_crop_screen);
	lv_obj_remove_style_all(top_bar);
	lv_obj_set_pos(top_bar, 0, cfg->top_bar_height);
	lv_obj_set_size(top_bar, cfg->screen_width, 38);
	lv_obj_set_style_bg_color(top_bar, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(top_bar, LV_OPA_60, 0);
	lv_obj_set_style_pad_hor(top_bar, 6, 0);
	lv_obj_set_flex_flow(top_bar, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(top_bar, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	crop_cancel_btn = crop_make_btn(top_bar, tr("cancel"), lv_color_make(55, 60, 75), crop_cancel_cb, NULL);

	crop_hud_label = lv_label_create(top_bar);
	lv_obj_set_style_text_font(crop_hud_label, &font_ui_14, 0);
	lv_obj_set_style_text_color(crop_hud_label, lv_color_white(), 0);
	lv_label_set_text(crop_hud_label, "100%");

	crop_save_btn = crop_make_btn(top_bar, tr("homescreen_save"), theme()->accent, crop_save_cb, NULL);

	lv_obj_t *bot_bar = lv_obj_create(glassbg_crop_screen);
	lv_obj_remove_style_all(bot_bar);
	lv_obj_set_size(bot_bar, cfg->screen_width, 76);
	lv_obj_align(bot_bar, LV_ALIGN_BOTTOM_MID, 0, 0);
	lv_obj_set_style_bg_color(bot_bar, lv_color_black(), 0);
	lv_obj_set_style_bg_opa(bot_bar, LV_OPA_70, 0);
	lv_obj_set_style_pad_all(bot_bar, 6, 0);
	lv_obj_set_style_pad_row(bot_bar, 6, 0);
	lv_obj_set_flex_flow(bot_bar, LV_FLEX_FLOW_COLUMN);

	lv_obj_t *zrow = lv_obj_create(bot_bar);
	lv_obj_remove_style_all(zrow);
	lv_obj_set_width(zrow, lv_pct(100));
	lv_obj_set_height(zrow, 28);
	lv_obj_set_style_pad_column(zrow, 6, 0);
	lv_obj_set_flex_flow(zrow, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(zrow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	lv_obj_t *zminus = crop_make_btn(zrow, "-", lv_color_make(50, 56, 72), crop_zoom_step_cb, (void *)(intptr_t)-20);
	lv_obj_set_width(zminus, 30);

	crop_zoom_slider = lv_slider_create(zrow);
	lv_slider_set_range(crop_zoom_slider, 100, 300);
	lv_slider_set_value(crop_zoom_slider, 100, LV_ANIM_OFF);
	lv_obj_set_flex_grow(crop_zoom_slider, 1);
	lv_obj_set_height(crop_zoom_slider, 8);
	lv_obj_set_style_bg_color(crop_zoom_slider, lv_color_make(80, 86, 104), LV_PART_MAIN);
	lv_obj_set_style_bg_color(crop_zoom_slider, theme()->accent, LV_PART_INDICATOR);
	lv_obj_set_style_bg_color(crop_zoom_slider, lv_color_white(), LV_PART_KNOB);
	lv_obj_set_style_pad_all(crop_zoom_slider, 4, LV_PART_KNOB);
	lv_obj_add_event_cb(crop_zoom_slider, crop_zoom_slider_cb, LV_EVENT_VALUE_CHANGED, NULL);
	lv_obj_add_event_cb(crop_zoom_slider, crop_zoom_released_cb, LV_EVENT_RELEASED, NULL);

	lv_obj_t *zplus = crop_make_btn(zrow, "+", lv_color_make(50, 56, 72), crop_zoom_step_cb, (void *)(intptr_t)20);
	lv_obj_set_width(zplus, 30);

	lv_obj_t *mrow = lv_obj_create(bot_bar);
	lv_obj_remove_style_all(mrow);
	lv_obj_set_width(mrow, lv_pct(100));
	lv_obj_set_height(mrow, 28);
	lv_obj_set_style_pad_column(mrow, 5, 0);
	lv_obj_set_flex_flow(mrow, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(mrow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

	crop_cover_btn = crop_make_btn(mrow, tr("homescreen_fit_cover"), theme()->accent, crop_fit_cb, (void *)(intptr_t)GLASSBG_FIT_COVER);
	lv_obj_set_flex_grow(crop_cover_btn, 1);
	crop_contain_btn = crop_make_btn(mrow, tr("homescreen_fit_contain"), lv_color_make(40, 44, 60), crop_fit_cb, (void *)(intptr_t)GLASSBG_FIT_CONTAIN);
	lv_obj_set_flex_grow(crop_contain_btn, 1);
	crop_reset_btn = crop_make_btn(mrow, tr("reset"), lv_color_make(40, 44, 60), crop_reset_cb, NULL);
	lv_obj_set_flex_grow(crop_reset_btn, 1);
}

void glassbgpage_init(gui_config_t *cfg) {
	panel_w = (int)cfg->screen_width;
	panel_h = (int)cfg->screen_height;
	gal_prev_w = bp_is_tempotec_v1() ? 130 : 184;
	gal_prev_h = bp_is_tempotec_v1() ? 195 : 276;

	lv_obj_t *container = settingsrow_page(glassbgpage_screen, cfg, "glassbg_title");
	wp_container = container;
	lv_obj_t *title = settingsrow_page_title(glassbgpage_screen);
	if (title) settingsrow_title_corner_slots(title, cfg, 2);

	wp_mode_btn = lv_btn_create(glassbgpage_screen);
	lv_obj_set_size(wp_mode_btn, LV_SIZE_CONTENT, 30);
	lv_obj_set_style_radius(wp_mode_btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_pad_hor(wp_mode_btn, 10, 0);
	lv_obj_set_style_bg_color(wp_mode_btn, theme()->panel, 0);
	lv_obj_set_style_border_width(wp_mode_btn, 1, 0);
	lv_obj_set_style_border_color(wp_mode_btn, theme()->accent, 0);
	lv_obj_set_style_border_opa(wp_mode_btn, LV_OPA_50, 0);
	lv_obj_set_style_shadow_width(wp_mode_btn, 0, 0);
	lv_obj_align(wp_mode_btn, LV_ALIGN_TOP_RIGHT, -(int)cfg->padding,
				 (int)cfg->top_bar_height + (int)cfg->padding + (settingsrow_corner_button_size(cfg) - 30) / 2);
	lv_obj_add_event_cb(wp_mode_btn, wp_toggle_mode_cb, LV_EVENT_CLICKED, NULL);
	wp_mode_lbl = lv_label_create(wp_mode_btn);
	lv_obj_set_style_text_font(wp_mode_lbl, &font_ui_14, 0);
	lv_label_set_text(wp_mode_lbl, tr("glassbg_browse_sd"));
	lv_obj_center(wp_mode_lbl);

	// --- Swipe-Preview Gallery (default view) ---
	gal_root = lv_obj_create(container);
	lv_obj_remove_style_all(gal_root);
	lv_obj_set_width(gal_root, lv_pct(100));
	lv_obj_set_height(gal_root, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(gal_root, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(gal_root, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_row(gal_root, 10, 0);
	lv_obj_set_scrollable(gal_root, false);

	lv_obj_t *stage = lv_obj_create(gal_root);
	lv_obj_remove_style_all(stage);
	lv_obj_set_width(stage, lv_pct(100));
	lv_obj_set_height(stage, gal_prev_h + 12);
	lv_obj_set_flex_flow(stage, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(stage, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_scrollable(stage, false);

	gal_prev_btn = lv_btn_create(stage);
	lv_obj_set_size(gal_prev_btn, 36, 56);
	lv_obj_set_style_radius(gal_prev_btn, 10, 0);
	lv_obj_set_style_bg_color(gal_prev_btn, theme()->panel, 0);
	lv_obj_set_style_shadow_width(gal_prev_btn, 0, 0);
	lv_obj_set_style_border_width(gal_prev_btn, 0, 0);
	lv_obj_add_event_cb(gal_prev_btn, gal_prev_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *pl = lv_label_create(gal_prev_btn);
	lv_label_set_text(pl, "<");
	lv_obj_set_style_text_font(pl, &font_ui_20_bold, 0);
	lv_obj_center(pl);

	gal_card = lv_obj_create(stage);
	lv_obj_remove_style_all(gal_card);
	lv_obj_set_size(gal_card, gal_prev_w, gal_prev_h);
	lv_obj_set_style_radius(gal_card, 16, 0);
	lv_obj_set_style_bg_color(gal_card, lv_color_make(18, 22, 32), 0);
	lv_obj_set_style_bg_opa(gal_card, LV_OPA_COVER, 0);
	lv_obj_set_style_border_width(gal_card, 2, 0);
	lv_obj_set_style_border_color(gal_card, lv_color_white(), 0);
	lv_obj_set_style_border_opa(gal_card, LV_OPA_20, 0);
	lv_obj_set_style_clip_corner(gal_card, true, 0);
	lv_obj_set_scrollable(gal_card, false);
	lv_obj_set_clickable(gal_card, true);
	lv_obj_add_event_cb(gal_card, gal_swipe_cb, LV_EVENT_PRESSED, NULL);
	lv_obj_add_event_cb(gal_card, gal_swipe_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(gal_card, gal_swipe_cb, LV_EVENT_PRESS_LOST, NULL);

	gal_img = lv_image_create(gal_card);
	lv_obj_set_size(gal_img, gal_prev_w, gal_prev_h);
	lv_obj_center(gal_img);
	lv_obj_set_clickable(gal_img, false);

	gal_active_badge = lv_obj_create(gal_card);
	lv_obj_remove_style_all(gal_active_badge);
	lv_obj_set_size(gal_active_badge, 28, 28);
	lv_obj_align(gal_active_badge, LV_ALIGN_TOP_RIGHT, -8, 8);
	lv_obj_set_style_radius(gal_active_badge, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(gal_active_badge, CHECK_GREEN, 0);
	lv_obj_set_style_bg_opa(gal_active_badge, LV_OPA_COVER, 0);
	lv_obj_set_clickable(gal_active_badge, false);
	lv_obj_t *chk = lv_image_create(gal_active_badge);
	lv_image_set_src(chk, &icon_check);
	theme_icon_fit_scale(chk, &icon_check, 16);
	lv_obj_set_style_image_recolor(chk, lv_color_white(), 0);
	lv_obj_set_style_image_recolor_opa(chk, LV_OPA_COVER, 0);
	lv_obj_center(chk);
	lv_obj_set_hidden(gal_active_badge, true);

	gal_next_btn = lv_btn_create(stage);
	lv_obj_set_size(gal_next_btn, 36, 56);
	lv_obj_set_style_radius(gal_next_btn, 10, 0);
	lv_obj_set_style_bg_color(gal_next_btn, theme()->panel, 0);
	lv_obj_set_style_shadow_width(gal_next_btn, 0, 0);
	lv_obj_set_style_border_width(gal_next_btn, 0, 0);
	lv_obj_add_event_cb(gal_next_btn, gal_next_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *nl = lv_label_create(gal_next_btn);
	lv_label_set_text(nl, ">");
	lv_obj_set_style_text_font(nl, &font_ui_20_bold, 0);
	lv_obj_center(nl);

	gal_meta_lbl = lv_label_create(gal_root);
	lv_obj_set_width(gal_meta_lbl, lv_pct(100));
	lv_label_set_long_mode(gal_meta_lbl, LV_LABEL_LONG_DOT);
	lv_obj_set_style_text_align(gal_meta_lbl, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_add_style(gal_meta_lbl, &theme_style_text, 0);
	lv_obj_set_style_text_font(gal_meta_lbl, &font_ui_16, 0);
	lv_label_set_text(gal_meta_lbl, tr("glassbg_default"));

	gal_hint_lbl = lv_label_create(gal_root);
	lv_obj_set_width(gal_hint_lbl, lv_pct(100));
	lv_obj_set_style_text_align(gal_hint_lbl, LV_TEXT_ALIGN_CENTER, 0);
	lv_obj_add_style(gal_hint_lbl, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(gal_hint_lbl, &font_clock_date, 0);
	lv_label_set_text(gal_hint_lbl, tr("glassbg_swipe_hint"));

	lv_obj_t *acts = lv_obj_create(gal_root);
	lv_obj_remove_style_all(acts);
	lv_obj_set_width(acts, lv_pct(100));
	lv_obj_set_height(acts, 40);
	lv_obj_set_flex_flow(acts, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(acts, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_column(acts, 8, 0);
	lv_obj_set_scrollable(acts, false);

	gal_apply_btn = crop_make_btn(acts, tr("glassbg_apply"), theme()->accent, gal_apply_cb, NULL);
	lv_obj_set_height(gal_apply_btn, 36);
	lv_obj_set_flex_grow(gal_apply_btn, 2);
	gal_apply_lbl = lv_obj_get_child(gal_apply_btn, 0);

	gal_crop_btn = crop_make_btn(acts, tr("glassbg_crop"), lv_color_make(46, 52, 68), gal_crop_cb, NULL);
	lv_obj_set_height(gal_crop_btn, 36);
	lv_obj_set_flex_grow(gal_crop_btn, 1);
	gal_crop_lbl = lv_obj_get_child(gal_crop_btn, 0);

	gal_del_btn = crop_make_btn(acts, tr("delete"), lv_color_hex(0x991B1B), gal_delete_cb, NULL);
	lv_obj_set_height(gal_del_btn, 36);
	lv_obj_set_flex_grow(gal_del_btn, 1);
	gal_del_lbl = lv_obj_get_child(gal_del_btn, 0);

	// --- Secondary SD Browser view ---
	wp_browse_box = lv_obj_create(container);
	lv_obj_remove_style_all(wp_browse_box);
	lv_obj_set_width(wp_browse_box, lv_pct(100));
	lv_obj_set_height(wp_browse_box, LV_SIZE_CONTENT);
	lv_obj_set_flex_flow(wp_browse_box, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(wp_browse_box, 8, 0);
	lv_obj_set_scrollable(wp_browse_box, false);
	lv_obj_set_hidden(wp_browse_box, true);

	lv_obj_t *def_row = settingsrow_action(wp_browse_box, "glassbg_default", wp_default_cb, NULL);
	wp_default_mark = lv_image_create(def_row);
	lv_image_set_src(wp_default_mark, &icon_check);
	lv_obj_set_style_image_recolor(wp_default_mark, CHECK_GREEN, 0);
	lv_obj_set_style_image_recolor_opa(wp_default_mark, LV_OPA_COVER, 0);
	lv_obj_align(wp_default_mark, LV_ALIGN_RIGHT_MID, 0, 0);
	lv_obj_set_hidden(wp_default_mark, true);

	settingsrow_action(wp_browse_box, "homescreen_wp_browse_card", wp_root_cb, NULL);

	wp_path_label = lv_label_create(wp_browse_box);
	lv_obj_set_width(wp_path_label, lv_pct(100));
	lv_label_set_long_mode(wp_path_label, LV_LABEL_LONG_DOT);
	lv_obj_add_style(wp_path_label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(wp_path_label, &font_ui_14, 0);
	lv_label_set_text(wp_path_label, "/");

	wp_empty_label = lv_label_create(wp_browse_box);
	lv_obj_set_width(wp_empty_label, lv_pct(100));
	lv_label_set_long_mode(wp_empty_label, LV_LABEL_LONG_WRAP);
	lv_obj_add_style(wp_empty_label, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(wp_empty_label, &font_ui_14, 0);
	lv_obj_set_hidden(wp_empty_label, true);

	wp_list = lv_obj_create(wp_browse_box);
	lv_obj_set_width(wp_list, lv_pct(100));
	lv_obj_set_height(wp_list, LV_SIZE_CONTENT);
	lv_obj_set_style_bg_opa(wp_list, 0, 0);
	lv_obj_set_style_border_width(wp_list, 0, 0);
	lv_obj_set_style_pad_all(wp_list, 0, 0);
	lv_obj_set_style_pad_row(wp_list, bp_is_tempotec_v1() ? 6 : 12, 0);
	lv_obj_set_scrollable(wp_list, false);
	lv_obj_set_flex_flow(wp_list, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(wp_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);

	build_crop_screen(cfg);

	lv_obj_add_event_cb(glassbgpage_screen, wp_screen_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	switcher_set_back_guard(glassbgpage_screen, wp_go_up);
	switcher_set_back_guard_peek(glassbgpage_screen, wp_can_go_up);
	theme_register_refresh(wp_paint_default_mark);
}
