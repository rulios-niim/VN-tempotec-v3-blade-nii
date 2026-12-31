/*
 * SD Photo Gallery — External microSD Plugin for V3 Blade Nii (ABI v1)
 *
 * Scans JPEG / PNG images across the microSD card (prioritizing /Pictures,
 * /Photos, /DCIM, /bg, /Screenshots, then root folders up to depth 3) and opens
 * any selected photo full-screen via host->picture_open_file().
 */

#include "sonix_plugin_api.h"
#include "lvgl/lvgl.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define MAX_PHOTOS 256
#define MAX_PATH_LEN 384

typedef struct {
	char path[MAX_PATH_LEN];
	char name[96];
	char rel_dir[160];
	unsigned long size_bytes;
} photo_item_t;

static const sonix_plugin_host_t *g_host = NULL;
static lv_obj_t *g_screen = NULL;
static lv_obj_t *g_list = NULL;
static lv_obj_t *g_count_lbl = NULL;
static photo_item_t *g_items = NULL;
static int g_item_count = 0;
static char g_sd_root[192];

static bool is_vi(void) {
	if (!g_host || !g_host->config_get) return false;
	const char *lang = g_host->config_get("ui", "language", "English");
	return lang && strcasecmp(lang, "Vietnamese") == 0;
}

static bool has_image_ext(const char *name) {
	if (!name) return false;
	const char *dot = strrchr(name, '.');
	if (!dot || dot == name) return false;
	return strcasecmp(dot, ".jpg") == 0 ||
		   strcasecmp(dot, ".jpeg") == 0 ||
		   strcasecmp(dot, ".png") == 0;
}

static bool skip_dir_name(const char *name) {
	if (!name || !name[0] || name[0] == '.') return true;
	static const char *const SKIP[] = {
		"System Volume Information",
		"SonixLink",
		"Plugins",
		"Fonts",
		"Themes",
		"Pets",
		"FOUND.000",
		NULL
	};
	for (int i = 0; SKIP[i]; i++) {
		if (strcasecmp(name, SKIP[i]) == 0) return true;
	}
	return false;
}

static bool path_already_added(const char *path) {
	for (int i = 0; i < g_item_count; i++) {
		if (strcmp(g_items[i].path, path) == 0) return true;
	}
	return false;
}

static void add_photo(const char *full_path, const char *name, unsigned long size_bytes) {
	if (!g_items || g_item_count >= MAX_PHOTOS) return;
	if (path_already_added(full_path)) return;

	photo_item_t *it = &g_items[g_item_count++];
	memset(it, 0, sizeof(*it));
	snprintf(it->path, sizeof(it->path), "%s", full_path);
	snprintf(it->name, sizeof(it->name), "%s", name);
	it->size_bytes = size_bytes;

	const char *rel = full_path;
	size_t rlen = strlen(g_sd_root);
	if (rlen > 0 && strncmp(full_path, g_sd_root, rlen) == 0) {
		rel = full_path + rlen;
	}
	const char *slash = strrchr(rel, '/');
	if (slash && slash > rel) {
		size_t dlen = (size_t)(slash - rel);
		if (dlen >= sizeof(it->rel_dir)) dlen = sizeof(it->rel_dir) - 1;
		memcpy(it->rel_dir, rel, dlen);
		it->rel_dir[dlen] = '\0';
	} else {
		snprintf(it->rel_dir, sizeof(it->rel_dir), "/");
	}
}

static void scan_dir_recursive(const char *dir_path, int depth) {
	if (!dir_path || depth > 3 || g_item_count >= MAX_PHOTOS) return;
	DIR *d = opendir(dir_path);
	if (!d) return;

	struct dirent *de;
	while ((de = readdir(d)) != NULL && g_item_count < MAX_PHOTOS) {
		if (de->d_name[0] == '.') continue;
		char full[MAX_PATH_LEN];
		int n = snprintf(full, sizeof(full), "%s/%s", dir_path, de->d_name);
		if (n <= 0 || n >= (int)sizeof(full)) continue;

		struct stat st;
		if (stat(full, &st) != 0) continue;

		if (S_ISDIR(st.st_mode)) {
			if (!skip_dir_name(de->d_name)) {
				scan_dir_recursive(full, depth + 1);
			}
		} else if (S_ISREG(st.st_mode) && has_image_ext(de->d_name)) {
			add_photo(full, de->d_name, (unsigned long)st.st_size);
		}
	}
	closedir(d);
}

static void scan_photos(void) {
	g_item_count = 0;
	if (!g_items) {
		g_items = (photo_item_t *)calloc(MAX_PHOTOS, sizeof(photo_item_t));
	}
	if (!g_items || !g_host || !g_host->sd_root) return;

	const char *root = g_host->sd_root();
	if (!root || !root[0]) return;
	snprintf(g_sd_root, sizeof(g_sd_root), "%s", root);
	size_t rlen = strlen(g_sd_root);
	while (rlen > 1 && g_sd_root[rlen - 1] == '/') {
		g_sd_root[--rlen] = '\0';
	}

	static const char *const PRIORITY[] = {
		"Pictures", "Photos", "DCIM", "bg", "Screenshots", NULL
	};
	for (int i = 0; PRIORITY[i] && g_item_count < MAX_PHOTOS; i++) {
		char sub[MAX_PATH_LEN];
		snprintf(sub, sizeof(sub), "%s/%s", g_sd_root, PRIORITY[i]);
		struct stat st;
		if (stat(sub, &st) == 0 && S_ISDIR(st.st_mode)) {
			scan_dir_recursive(sub, 1);
		}
	}
	scan_dir_recursive(g_sd_root, 0);
}

static void format_size(unsigned long bytes, char *out, size_t out_sz) {
	if (bytes >= 1024UL * 1024UL) {
		snprintf(out, out_sz, "%.1f MB", (double)bytes / (1024.0 * 1024.0));
	} else if (bytes >= 1024UL) {
		snprintf(out, out_sz, "%lu KB", bytes / 1024UL);
	} else {
		snprintf(out, out_sz, "%lu B", bytes);
	}
}

static void back_cb(lv_event_t *e) {
	(void)e;
	if (g_host && g_host->screen_back) g_host->screen_back();
}

static void item_cb(lv_event_t *e) {
	int idx = (int)(intptr_t)lv_event_get_user_data(e);
	if (!g_items || idx < 0 || idx >= g_item_count) return;
	if (g_host && g_host->picture_open_file) {
		if (!g_host->picture_open_file(g_items[idx].path) && g_host->toast_error) {
			g_host->toast_error(is_vi() ? "Không mở được ảnh này" : "Cannot open image");
		}
	} else if (g_host && g_host->toast_error) {
		g_host->toast_error(is_vi() ? "Firmware chưa hỗ trợ trình xem ảnh" : "Image viewer unavailable");
	}
}

static void populate_ui(void) {
	if (!g_list) return;
	bool vi = is_vi();
	lv_obj_clean(g_list);

	if (g_count_lbl) {
		char buf[64];
		snprintf(buf, sizeof(buf), vi ? "%d ảnh trên thẻ nhớ" : "%d photos on microSD", g_item_count);
		lv_label_set_text(g_count_lbl, buf);
	}

	if (g_item_count <= 0) {
		lv_obj_t *empty = lv_label_create(g_list);
		lv_label_set_text(empty, vi
			? "Chưa tìm thấy ảnh (.jpg / .jpeg / .png)\ntrong /Pictures, /Photos, /DCIM, /bg hoặc thẻ nhớ."
			: "No .jpg / .jpeg / .png photos found\nin /Pictures, /Photos, /DCIM, /bg or microSD root.");
		lv_label_set_long_mode(empty, LV_LABEL_LONG_WRAP);
		lv_obj_set_width(empty, lv_pct(100));
		lv_obj_set_style_text_align(empty, LV_TEXT_ALIGN_CENTER, 0);
		lv_obj_set_style_text_color(empty, lv_color_hex(0x9CA3AF), 0);
		lv_obj_set_style_pad_top(empty, 36, 0);
		return;
	}

	for (int i = 0; i < g_item_count; i++) {
		const photo_item_t *it = &g_items[i];

		lv_obj_t *card = lv_btn_create(g_list);
		lv_obj_set_width(card, lv_pct(100));
		lv_obj_set_height(card, LV_SIZE_CONTENT);
		lv_obj_set_style_bg_color(card, lv_color_hex(0x1E293B), 0);
		lv_obj_set_style_bg_color(card, lv_color_hex(0x334155), LV_STATE_PRESSED);
		lv_obj_set_style_border_width(card, 1, 0);
		lv_obj_set_style_border_color(card, lv_color_hex(0x334155), 0);
		lv_obj_set_style_radius(card, 10, 0);
		lv_obj_set_style_shadow_width(card, 0, 0);
		lv_obj_set_style_pad_hor(card, 12, 0);
		lv_obj_set_style_pad_ver(card, 10, 0);
		lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
		lv_obj_set_style_pad_row(card, 3, 0);
		lv_obj_add_event_cb(card, item_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);

		lv_obj_t *nl = lv_label_create(card);
		lv_label_set_text(nl, it->name);
		lv_label_set_long_mode(nl, LV_LABEL_LONG_DOT);
		lv_obj_set_width(nl, lv_pct(100));
		lv_obj_set_style_text_color(nl, lv_color_hex(0xF8FAFC), 0);

		char sz[24];
		char sub[200];
		format_size(it->size_bytes, sz, sizeof(sz));
		snprintf(sub, sizeof(sub), "%s  •  %s", it->rel_dir, sz);

		lv_obj_t *sl = lv_label_create(card);
		lv_label_set_text(sl, sub);
		lv_label_set_long_mode(sl, LV_LABEL_LONG_DOT);
		lv_obj_set_width(sl, lv_pct(100));
		lv_obj_set_style_text_color(sl, lv_color_hex(0x94A3B8), 0);
	}
}

static void rescan_cb(lv_event_t *e) {
	(void)e;
	scan_photos();
	populate_ui();
	if (g_host && g_host->toast_info) {
		g_host->toast_info(is_vi() ? "Đã quét lại thư viện ảnh" : "Photo library rescanned");
	}
}

static void build_screen(void) {
	if (g_screen || !g_host || !g_host->screen_create) return;
	bool vi = is_vi();

	g_screen = (lv_obj_t *)g_host->screen_create();
	if (!g_screen) return;
	lv_obj_set_style_bg_color(g_screen, lv_color_hex(0x0F172A), 0);
	lv_obj_set_style_bg_opa(g_screen, LV_OPA_COVER, 0);

	int w = g_host->screen_width > 0 ? g_host->screen_width : 320;
	int h = g_host->screen_height > 0 ? g_host->screen_height : 480;

	/* Header bar */
	lv_obj_t *hdr = lv_obj_create(g_screen);
	lv_obj_remove_style_all(hdr);
	lv_obj_set_pos(hdr, 0, 28);
	lv_obj_set_size(hdr, w, 44);
	lv_obj_set_style_pad_hor(hdr, 10, 0);
	lv_obj_set_flex_flow(hdr, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(hdr, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	lv_obj_set_style_pad_column(hdr, 8, 0);

	lv_obj_t *back = lv_btn_create(hdr);
	lv_obj_set_size(back, 36, 34);
	lv_obj_set_style_radius(back, 10, 0);
	lv_obj_set_style_bg_color(back, lv_color_hex(0x1E293B), 0);
	lv_obj_set_style_shadow_width(back, 0, 0);
	lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *bl = lv_label_create(back);
	lv_label_set_text(bl, "<");
	lv_obj_set_style_text_color(bl, lv_color_hex(0xF8FAFC), 0);
	lv_obj_center(bl);

	lv_obj_t *title = lv_label_create(hdr);
	lv_label_set_text(title, vi ? "Thư viện Ảnh" : "Photo Gallery");
	lv_obj_set_flex_grow(title, 1);
	lv_obj_set_style_text_color(title, lv_color_hex(0xF8FAFC), 0);

	lv_obj_t *rescan = lv_btn_create(hdr);
	lv_obj_set_size(rescan, LV_SIZE_CONTENT, 32);
	lv_obj_set_style_pad_hor(rescan, 10, 0);
	lv_obj_set_style_radius(rescan, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_bg_color(rescan, lv_color_hex(0x38BDF8), 0);
	lv_obj_set_style_shadow_width(rescan, 0, 0);
	lv_obj_add_event_cb(rescan, rescan_cb, LV_EVENT_CLICKED, NULL);
	lv_obj_t *rl = lv_label_create(rescan);
	lv_label_set_text(rl, vi ? "Quét" : "Scan");
	lv_obj_set_style_text_color(rl, lv_color_hex(0x0F172A), 0);
	lv_obj_center(rl);

	g_count_lbl = lv_label_create(g_screen);
	lv_obj_set_pos(g_count_lbl, 14, 74);
	lv_obj_set_width(g_count_lbl, w - 28);
	lv_obj_set_style_text_color(g_count_lbl, lv_color_hex(0x94A3B8), 0);

	g_list = lv_obj_create(g_screen);
	lv_obj_remove_style_all(g_list);
	lv_obj_set_pos(g_list, 10, 96);
	lv_obj_set_size(g_list, w - 20, h - 104);
	lv_obj_set_flex_flow(g_list, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_row(g_list, 8, 0);
	lv_obj_set_style_pad_bottom(g_list, 16, 0);
	lv_obj_set_scroll_dir(g_list, LV_DIR_VER);
}

static bool gallery_init(const sonix_plugin_host_t *host) {
	g_host = host;
	if (!g_items) {
		g_items = (photo_item_t *)calloc(MAX_PHOTOS, sizeof(photo_item_t));
	}
	return g_items != NULL;
}

static void gallery_open(void) {
	if (!g_screen) {
		build_screen();
	}
	scan_photos();
	populate_ui();
	if (g_screen && g_host && g_host->screen_switch) {
		g_host->screen_switch(g_screen);
	}
}

static void gallery_deinit(void) {
	if (g_screen) {
		lv_obj_delete(g_screen);
		g_screen = NULL;
		g_list = NULL;
		g_count_lbl = NULL;
	}
	if (g_items) {
		free(g_items);
		g_items = NULL;
	}
	g_item_count = 0;
}

static const sonix_plugin_info_t g_info = {
	.abi_version = SONIX_PLUGIN_ABI_VERSION,
	.id = "sd_photo_gallery",
	.name = "SD Photo Gallery",
	.version = "1.0.0",
	.author = "V3 Blade Nii",
	.description = "Browse and view all JPEG/PNG photos across your microSD card.",
	.on_init = gallery_init,
	.on_open = gallery_open,
	.on_deinit = gallery_deinit,
};

const sonix_plugin_info_t *sonix_plugin_register(void) {
	return &g_info;
}
