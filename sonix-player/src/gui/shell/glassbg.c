#include "glassbg.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "src/gui/board_profile.h"
#include "src/gui/shell/glasswallpaper.h"
#include "src/gui/shell/gui.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/config.h"
#include "src/system/core/respath.h"
#include "src/system/image/jpeg_planes.h"
#include "src/system/image/jpeg_scaled.h"
#include "src/system/image/png_scaled.h"
#include <unistd.h>

#define DIR_NAME "bg"
#define LEGACY_DIR_NAME "Wallpaper"

// The same decode budget the boot picture uses: a camera-sized JPEG is read,
// but never beyond what the scaled decoders can fit beside the interface.
#define MAX_SOURCE_BYTES (12u * 1024u * 1024u)
#define PLANES_BUDGET_BYTES (12u * 1024u * 1024u)

static char card_root[512];
static char wallpaper_path[GLASSBG_PATH_MAX];
static int dim_percent = GLASSBG_DIM_DEFAULT;
static int crop_fit = GLASSBG_FIT_COVER;
static int crop_zoom = 100;
static int crop_pan_x = 0;
static int crop_pan_y = 0;

static uint8_t *custom_px;
static lv_image_dsc_t custom_dsc;
static bool custom_active;
static bool pending;

// The blurred-artwork background: the playing track's cover, blurred to the
// panel by the player and handed over here. It outranks the wallpaper while
// music is actively playing; paused/stopped or disabled, the wallpaper returns.
static bool artwork_mode;
static uint8_t *artwork_px;
static lv_image_dsc_t artwork_dsc;
static bool artwork_active;
static bool random_mode;

static int clamp_int(int v, int lo, int hi) {
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}

const lv_image_dsc_t *glassbg_source(void) {
	if (artwork_active) {
		return &artwork_dsc;
	}
	return custom_active ? &custom_dsc : &glass_wallpaper_dsc;
}

bool glassbg_artwork_enabled(void) {
	return artwork_mode;
}

static void set_artwork(uint8_t *px, int w, int h) {
	free(artwork_px);
	artwork_px = px;
	memset(&artwork_dsc, 0, sizeof(artwork_dsc));
	if (px) {
		artwork_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
		artwork_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
		artwork_dsc.header.w = (uint32_t)w;
		artwork_dsc.header.h = (uint32_t)h;
		artwork_dsc.header.stride = (uint32_t)(w * 2);
		artwork_dsc.data_size = (size_t)w * (size_t)h * 2;
		artwork_dsc.data = px;
		artwork_active = true;
	} else {
		artwork_active = false;
	}
}

void glassbg_set_artwork(bool on) {
	if (artwork_mode == on) {
		return;
	}
	artwork_mode = on;
	config_set_bool("ui", "glass_bg_artwork", on);
	config_save();
	if (!on) {
		set_artwork(NULL, 0, 0);
	}
	theme_repaint();
}

void glassbg_install_artwork(uint8_t *px, int panel_w, int panel_h) {
	if (!px) {
		return;
	}
	set_artwork(px, panel_w, panel_h);
	theme_repaint();
}

void glassbg_clear_artwork(void) {
	if (!artwork_active) {
		return;
	}
	set_artwork(NULL, 0, 0);
	theme_repaint();
}

lv_opa_t glassbg_dim_opa(void) {
	return (lv_opa_t)(dim_percent * 255 / 100);
}

int glassbg_dim_percent(void) {
	return dim_percent;
}

const char *glassbg_card_root(void) {
	return card_root;
}

const char *glassbg_current_path(void) {
	return wallpaper_path;
}

const char *glassbg_current_name(void) {
	if (!wallpaper_path[0]) {
		return "";
	}
	const char *slash = strrchr(wallpaper_path, '/');
	return slash ? slash + 1 : wallpaper_path;
}

void glassbg_get_crop(int *fit, int *zoom, int *pan_x, int *pan_y) {
	if (fit) *fit = crop_fit;
	if (zoom) *zoom = crop_zoom;
	if (pan_x) *pan_x = crop_pan_x;
	if (pan_y) *pan_y = crop_pan_y;
}

const char *glassbg_dir(void) {
	static char dir[600];
	if (!card_root[0]) {
		dir[0] = '\0';
		return dir;
	}
	snprintf(dir, sizeof(dir), "%s/%s", card_root, DIR_NAME);
	return dir;
}

// ---------------------------------------------------------------------------
// The folder (legacy Wallpaper/ helper)
// ---------------------------------------------------------------------------

static bool picture_name(const char *name) {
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

int glassbg_list(char names[][GLASSBG_NAME_MAX + 1], int max) {
	int count = 0;
	const char *dir = glassbg_dir();
	if (!dir[0]) {
		return 0;
	}
	DIR *d = opendir(dir);
	if (!d) {
		return 0;
	}
	struct dirent *e;
	while ((e = readdir(d)) != NULL && count < max) {
		if (!picture_name(e->d_name)) {
			continue;
		}
		snprintf(names[count], GLASSBG_NAME_MAX + 1, "%s", e->d_name);
		count++;
	}
	closedir(d);
	for (int i = 1; i < count; i++) {
		char key[GLASSBG_NAME_MAX + 1];
		snprintf(key, sizeof(key), "%s", names[i]);
		int j = i - 1;
		while (j >= 0 && strcasecmp(names[j], key) > 0) {
			snprintf(names[j + 1], GLASSBG_NAME_MAX + 1, "%s", names[j]);
			j--;
		}
		snprintf(names[j + 1], GLASSBG_NAME_MAX + 1, "%s", key);
	}
	return count;
}

// ---------------------------------------------------------------------------
// Decode & Crop/Resize renderer (no LVGL state; safe off the interface thread)
// ---------------------------------------------------------------------------

static uint8_t *read_whole(const char *path, size_t *out_size) {
	FILE *f = fopen(path, "rb");
	if (!f) {
		return NULL;
	}
	if (fseek(f, 0, SEEK_END) != 0) {
		fclose(f);
		return NULL;
	}
	long sz = ftell(f);
	if (sz <= 0 || (unsigned long)sz > MAX_SOURCE_BYTES || fseek(f, 0, SEEK_SET) != 0) {
		fclose(f);
		return NULL;
	}
	uint8_t *data = malloc((size_t)sz);
	if (!data) {
		fclose(f);
		return NULL;
	}
	if (fread(data, 1, (size_t)sz, f) != (size_t)sz) {
		free(data);
		fclose(f);
		return NULL;
	}
	fclose(f);
	*out_size = (size_t)sz;
	return data;
}

uint8_t *glassbg_decode_rgb(const char *full_path, int panel_w, int panel_h, int *out_w, int *out_h) {
	if (!full_path || !full_path[0] || panel_w <= 0 || panel_h <= 0 || !out_w || !out_h) {
		return NULL;
	}
	size_t size = 0;
	uint8_t *data = read_whole(full_path, &size);
	if (!data) {
		return NULL;
	}
	int target_short = (panel_w < panel_h ? panel_w : panel_h) * 2;
	int target_long = (panel_w > panel_h ? panel_w : panel_h) * 2;
	uint8_t *rgb = NULL;
	if (size >= 2 && data[0] == 0xFF && data[1] == 0xD8) {
		rgb = jpeg_scaled_decode(data, size, target_short, out_w, out_h, NULL, NULL);
		if (!rgb) {
			rgb = jpeg_planes_decode(data, size, target_long, PLANES_BUDGET_BYTES, out_w, out_h, NULL);
		}
	} else if (size >= 8 && data[0] == 0x89 && data[1] == 'P') {
		rgb = png_scaled_decode(data, size, target_short, out_w, out_h);
	}
	free(data);
	return rgb;
}

uint8_t *glassbg_default_to_rgb(int *out_w, int *out_h) {
	int sw = (int)glass_wallpaper_dsc.header.w;
	int sh = (int)glass_wallpaper_dsc.header.h;
	if (sw <= 0 || sh <= 0 || !glass_wallpaper_dsc.data || !out_w || !out_h) {
		return NULL;
	}
	uint8_t *rgb = malloc((size_t)sw * (size_t)sh * 3);
	if (!rgb) {
		return NULL;
	}
	const uint16_t *src = (const uint16_t *)glass_wallpaper_dsc.data;
	for (int i = 0; i < sw * sh; i++) {
		uint16_t p = src[i];
		rgb[i * 3 + 0] = (uint8_t)(((p >> 11) & 0x1F) * 255 / 31);
		rgb[i * 3 + 1] = (uint8_t)(((p >> 5) & 0x3F) * 255 / 63);
		rgb[i * 3 + 2] = (uint8_t)((p & 0x1F) * 255 / 31);
	}
	*out_w = sw;
	*out_h = sh;
	return rgb;
}

void glassbg_render_rgb565(const uint8_t *src, int sw, int sh, uint8_t *dst, int dw, int dh,
						   int fit_mode, int zoom, int pan_x, int pan_y, bool bilinear) {
	if (!src || !dst || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) {
		return;
	}
	float scale_w = (float)dw / (float)sw;
	float scale_h = (float)dh / (float)sh;
	float base_scale = (fit_mode == GLASSBG_FIT_COVER) ? (scale_w > scale_h ? scale_w : scale_h)
													   : (scale_w < scale_h ? scale_w : scale_h);
	float scale = base_scale * ((float)clamp_int(zoom, 100, 300) / 100.0f);
	if (scale < 0.001f) {
		scale = 0.001f;
	}

	float draw_w = (float)sw * scale;
	float draw_h = (float)sh * scale;
	float max_shift_x = (draw_w > (float)dw) ? (draw_w - (float)dw) * 0.5f : 0.0f;
	float max_shift_y = (draw_h > (float)dh) ? (draw_h - (float)dh) * 0.5f : 0.0f;
	float off_x = ((float)dw - draw_w) * 0.5f + ((float)clamp_int(pan_x, -100, 100) / 100.0f) * max_shift_x;
	float off_y = ((float)dh - draw_h) * 0.5f + ((float)clamp_int(pan_y, -100, 100) / 100.0f) * max_shift_y;
	float inv_scale = 1.0f / scale;

	int32_t step = (int32_t)(inv_scale * 65536.0f + 0.5f);
	int32_t sx_start = (int32_t)((-off_x) * inv_scale * 65536.0f);
	int32_t sy_fp = (int32_t)((-off_y) * inv_scale * 65536.0f);
	const uint16_t letterbox = 0x0842; // deep dark #080a12 for Contain mode
	uint16_t *out = (uint16_t *)dst;

	for (int dy = 0; dy < dh; dy++, sy_fp += step) {
		int iy = sy_fp >> 16;
		uint16_t *row_out = out + (size_t)dy * (size_t)dw;
		if (iy < 0 || iy >= sh) {
			for (int dx = 0; dx < dw; dx++) {
				row_out[dx] = letterbox;
			}
			continue;
		}
		int32_t sx_fp = sx_start;
		if (!bilinear) {
			const uint8_t *row_src = src + (size_t)iy * (size_t)sw * 3;
			for (int dx = 0; dx < dw; dx++, sx_fp += step) {
				int ix = sx_fp >> 16;
				if (ix < 0 || ix >= sw) {
					row_out[dx] = letterbox;
				} else {
					const uint8_t *p = row_src + (size_t)ix * 3;
					row_out[dx] = (uint16_t)(((p[0] >> 3) << 11) | ((p[1] >> 2) << 5) | (p[2] >> 3));
				}
			}
		} else {
			int iy1 = (iy + 1 < sh) ? iy + 1 : iy;
			uint32_t fy = (uint32_t)((sy_fp >> 8) & 0xFF);
			uint32_t ify = 256u - fy;
			const uint8_t *r0 = src + (size_t)iy * (size_t)sw * 3;
			const uint8_t *r1 = src + (size_t)iy1 * (size_t)sw * 3;
			for (int dx = 0; dx < dw; dx++, sx_fp += step) {
				int ix = sx_fp >> 16;
				if (ix < 0 || ix >= sw) {
					row_out[dx] = letterbox;
					continue;
				}
				int ix1 = (ix + 1 < sw) ? ix + 1 : ix;
				uint32_t fx = (uint32_t)((sx_fp >> 8) & 0xFF);
				uint32_t ifx = 256u - fx;
				const uint8_t *p00 = r0 + (size_t)ix * 3;
				const uint8_t *p10 = r0 + (size_t)ix1 * 3;
				const uint8_t *p01 = r1 + (size_t)ix * 3;
				const uint8_t *p11 = r1 + (size_t)ix1 * 3;
				uint32_t w00 = ifx * ify;
				uint32_t w10 = fx * ify;
				uint32_t w01 = ifx * fy;
				uint32_t w11 = fx * fy;
				uint32_t r = (p00[0] * w00 + p10[0] * w10 + p01[0] * w01 + p11[0] * w11) >> 16;
				uint32_t g = (p00[1] * w00 + p10[1] * w10 + p01[1] * w01 + p11[1] * w11) >> 16;
				uint32_t b = (p00[2] * w00 + p10[2] * w10 + p01[2] * w01 + p11[2] * w11) >> 16;
				row_out[dx] = (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
			}
		}
	}
}

uint8_t *glassbg_decode_file(const char *path, int panel_w, int panel_h) {
	int sw = 0, sh = 0;
	uint8_t *rgb = glassbg_decode_rgb(path, panel_w, panel_h, &sw, &sh);
	if (!rgb || sw <= 0 || sh <= 0) {
		free(rgb);
		return NULL;
	}
	uint8_t *px = malloc((size_t)panel_w * (size_t)panel_h * 2);
	if (px) {
		glassbg_render_rgb565(rgb, sw, sh, px, panel_w, panel_h, GLASSBG_FIT_COVER, 100, 0, 0, true);
	}
	free(rgb);
	return px;
}

// ---------------------------------------------------------------------------
// The active picture (interface thread)
// ---------------------------------------------------------------------------

static void set_custom(uint8_t *px, int w, int h) {
	free(custom_px);
	custom_px = px;
	memset(&custom_dsc, 0, sizeof(custom_dsc));
	if (px) {
		custom_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
		custom_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
		custom_dsc.header.w = (uint32_t)w;
		custom_dsc.header.h = (uint32_t)h;
		custom_dsc.header.stride = (uint32_t)(w * 2);
		custom_dsc.data_size = (size_t)w * (size_t)h * 2;
		custom_dsc.data = px;
		custom_active = true;
	} else {
		custom_active = false;
	}
}

static void save_wallpaper_config(void) {
	config_set("ui", "glass_wallpaper", wallpaper_path);
	config_set_int("ui", "glass_wallpaper_fit", crop_fit);
	config_set_int("ui", "glass_wallpaper_zoom", crop_zoom);
	config_set_int("ui", "glass_wallpaper_pan_x", crop_pan_x);
	config_set_int("ui", "glass_wallpaper_pan_y", crop_pan_y);
	config_save();
}

void glassbg_install(uint8_t *px, int panel_w, int panel_h, const char *name) {
	if (!px) {
		return;
	}
	glassbg_install_cropped(px, panel_w, panel_h, name, GLASSBG_FIT_COVER, 100, 0, 0);
}

void glassbg_install_cropped(uint8_t *px, int panel_w, int panel_h, const char *rel_path,
							 int fit_mode, int zoom, int pan_x, int pan_y) {
	set_custom(px, panel_w, panel_h);
	snprintf(wallpaper_path, sizeof(wallpaper_path), "%s", rel_path ? rel_path : "");
	crop_fit = (fit_mode == GLASSBG_FIT_CONTAIN) ? GLASSBG_FIT_CONTAIN : GLASSBG_FIT_COVER;
	crop_zoom = clamp_int(zoom, 100, 300);
	crop_pan_x = clamp_int(pan_x, -100, 100);
	crop_pan_y = clamp_int(pan_y, -100, 100);
	save_wallpaper_config();
	pending = false;
	theme_repaint();
}

void glassbg_reset(void) {
	set_custom(NULL, 0, 0);
	wallpaper_path[0] = '\0';
	crop_fit = GLASSBG_FIT_COVER;
	crop_zoom = 100;
	crop_pan_x = 0;
	crop_pan_y = 0;
	save_wallpaper_config();
	pending = false;
	theme_repaint();
}

static int dim_clamp(int percent) {
	return clamp_int(percent, 0, GLASSBG_DIM_MAX);
}

void glassbg_set_dim(int percent) {
	dim_percent = dim_clamp(percent);
	config_set_int("ui", "glass_wallpaper_dim", dim_percent);
	config_save();
	theme_repaint();
}

void glassbg_preview_dim(int percent) {
	dim_percent = dim_clamp(percent);
	theme_repaint();
}

// Resolve a saved relative path on the card, falling back to Wallpaper/<name>
// for legacy bare filenames from older builds.
static bool resolve_full_path(char *out, size_t out_sz) {
	if (!wallpaper_path[0] || !card_root[0]) {
		return false;
	}
	snprintf(out, out_sz, "%s/%s", card_root, wallpaper_path);
	struct stat st;
	if (stat(out, &st) == 0 && S_ISREG(st.st_mode)) {
		return true;
	}
	if (!strchr(wallpaper_path, '/')) {
		snprintf(out, out_sz, "%s/%s/%s", card_root, DIR_NAME, wallpaper_path);
		if (stat(out, &st) == 0 && S_ISREG(st.st_mode)) {
			return true;
		}
		snprintf(out, out_sz, "%s/%s/%s", card_root, LEGACY_DIR_NAME, wallpaper_path);
		if (stat(out, &st) == 0 && S_ISREG(st.st_mode)) {
			return true;
		}
	}
	return false;
}

void glassbg_sync(void) {
	if (!pending) {
		return;
	}
	pending = false;

	bool default_crop = (crop_fit == GLASSBG_FIT_COVER && crop_zoom == 100 && crop_pan_x == 0 && crop_pan_y == 0);
	if (!wallpaper_path[0] && default_crop) {
		set_custom(NULL, 0, 0);
		return;
	}

	lv_display_t *disp = lv_display_get_default();
	int w = disp ? (int)lv_display_get_horizontal_resolution(disp) : bp_screen_w();
	int h = disp ? (int)lv_display_get_vertical_resolution(disp) : bp_screen_h();
	if (w <= 0) w = bp_screen_w();
	if (h <= 0) h = bp_screen_h();

	int sw = 0, sh = 0;
	uint8_t *rgb = NULL;
	if (wallpaper_path[0]) {
		char full[1024];
		if (resolve_full_path(full, sizeof(full))) {
			rgb = glassbg_decode_rgb(full, w, h, &sw, &sh);
		}
	} else {
		rgb = glassbg_default_to_rgb(&sw, &sh);
	}

	if (!rgb || sw <= 0 || sh <= 0) {
		free(rgb);
		set_custom(NULL, 0, 0);
		return;
	}
	uint8_t *px = malloc((size_t)w * (size_t)h * 2);
	if (px) {
		glassbg_render_rgb565(rgb, sw, sh, px, w, h, crop_fit, crop_zoom, crop_pan_x, crop_pan_y, true);
	}
	free(rgb);
	set_custom(px, w, h);
}

static void reload_posted(void *unused) {
	(void)unused;
	glassbg_sync();
	theme_repaint();
}

static bool copy_bg_file(const char *src, const char *dst) {
	FILE *in = fopen(src, "rb");
	if (!in) return false;
	FILE *out = fopen(dst, "wb");
	if (!out) {
		fclose(in);
		return false;
	}
	char buf[4096];
	size_t n;
	bool ok = true;
	while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
		if (fwrite(buf, 1, n, out) != n) {
			ok = false;
			break;
		}
	}
	if (ferror(in)) ok = false;
	fclose(in);
	if (fclose(out) != 0) ok = false;
	if (!ok) remove(dst);
	return ok;
}

// One-time seed of bundled default wallpapers onto <card>/bg/ so users can
// preview, crop, or permanently delete any of them from SD.
static void glassbg_seed_defaults(const char *root) {
	if (!root || !root[0]) return;
	char dst_dir[768], marker[832];
	if (snprintf(dst_dir, sizeof(dst_dir), "%s/" DIR_NAME, root) >= (int)sizeof(dst_dir)) return;
	mkdir(dst_dir, 0755);
	if (snprintf(marker, sizeof(marker), "%s/.v3_default_bg_v1", dst_dir) >= (int)sizeof(marker)) return;
	if (access(marker, F_OK) == 0) return;

	static const char *const src_dirs[] = {
		SONIX_RESOURCE_DIR "/wallpapers",
		RESOURCE_DIR "/wallpapers",
		"assets/wallpapers",
		"../sonix-packer/assets/V3_Blaze/usr/resource/sonix/wallpapers",
		NULL,
	};
	const char *src_dir = NULL;
	for (int i = 0; src_dirs[i]; i++) {
		DIR *test = opendir(src_dirs[i]);
		if (test) {
			closedir(test);
			src_dir = src_dirs[i];
			break;
		}
	}
	if (!src_dir) return;

	DIR *d = opendir(src_dir);
	if (!d) return;
	int copied = 0;
	int seen = 0;
	struct dirent *e;
	while ((e = readdir(d)) != NULL) {
		if (!picture_name(e->d_name)) continue;
		seen++;
		char sp[1024], dp[1024];
		if (snprintf(sp, sizeof(sp), "%s/%s", src_dir, e->d_name) >= (int)sizeof(sp)) continue;
		if (snprintf(dp, sizeof(dp), "%s/%s", dst_dir, e->d_name) >= (int)sizeof(dp)) continue;
		if (access(dp, F_OK) == 0) continue;
		if (copy_bg_file(sp, dp)) copied++;
	}
	closedir(d);

	if (seen > 0 || copied > 0) {
		FILE *mf = fopen(marker, "wb");
		if (mf) {
			fputs("ok\n", mf);
			fclose(mf);
		}
	}
}

bool glassbg_apply_rel_path(const char *rel_path) {
	if (!rel_path || !rel_path[0]) {
		glassbg_reset();
		return true;
	}
	if (!card_root[0]) {
		return false;
	}
	char full[1024];
	snprintf(full, sizeof(full), "%s/%s", card_root, rel_path);
	struct stat st;
	if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) {
		if (!strchr(rel_path, '/')) {
			snprintf(full, sizeof(full), "%s/" DIR_NAME "/%s", card_root, rel_path);
			if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) {
				return false;
			}
		} else {
			return false;
		}
	}
	lv_display_t *disp = lv_display_get_default();
	int w = disp ? (int)lv_display_get_horizontal_resolution(disp) : bp_screen_w();
	int h = disp ? (int)lv_display_get_vertical_resolution(disp) : bp_screen_h();
	if (w <= 0) w = bp_screen_w();
	if (h <= 0) h = bp_screen_h();
	uint8_t *px = glassbg_decode_file(full, w, h);
	if (!px) {
		return false;
	}
	glassbg_install_cropped(px, w, h, rel_path, GLASSBG_FIT_COVER, 100, 0, 0);
	return true;
}

void glassbg_set_root(const char *root) {
	snprintf(card_root, sizeof(card_root), "%s", root ? root : "");
	if (card_root[0]) {
		glassbg_seed_defaults(card_root);
	}
	pending = true;
	gui_post(reload_posted, NULL);
}

void glassbg_init(void) {
	dim_percent = dim_clamp((int)config_get_int("ui", "glass_wallpaper_dim", GLASSBG_DIM_DEFAULT));
	artwork_mode = config_get_bool("ui", "glass_bg_artwork", false);
	random_mode = config_get_bool("ui", "glass_bg_random", false);

	const char *saved = config_get("ui", "glass_wallpaper", "");
	if (saved && saved[0]) {
		snprintf(wallpaper_path, sizeof(wallpaper_path), "%s", saved);
		crop_fit = (int)config_get_int("ui", "glass_wallpaper_fit", GLASSBG_FIT_COVER);
		crop_zoom = (int)config_get_int("ui", "glass_wallpaper_zoom", 100);
		crop_pan_x = (int)config_get_int("ui", "glass_wallpaper_pan_x", 0);
		crop_pan_y = (int)config_get_int("ui", "glass_wallpaper_pan_y", 0);
	} else {
		// One-time migration from legacy [homescreen] wallpaper config.
		const char *hs_wp = config_get("homescreen", "wallpaper", "");
		snprintf(wallpaper_path, sizeof(wallpaper_path), "%s", hs_wp ? hs_wp : "");
		crop_fit = (int)config_get_int("homescreen", "fit", GLASSBG_FIT_COVER);
		crop_zoom = (int)config_get_int("homescreen", "zoom", 100);
		crop_pan_x = (int)config_get_int("homescreen", "pan_x", 0);
		crop_pan_y = (int)config_get_int("homescreen", "pan_y", 0);
		if (wallpaper_path[0]) {
			save_wallpaper_config();
		}
	}
	crop_fit = (crop_fit == GLASSBG_FIT_CONTAIN) ? GLASSBG_FIT_CONTAIN : GLASSBG_FIT_COVER;
	crop_zoom = clamp_int(crop_zoom, 100, 300);
	crop_pan_x = clamp_int(crop_pan_x, -100, 100);
	crop_pan_y = clamp_int(crop_pan_y, -100, 100);
	pending = true;
}

bool glassbg_random_enabled(void) {
	return random_mode;
}

void glassbg_set_random(bool on) {
	random_mode = on;
	config_set_bool("ui", "glass_bg_random", on);
	config_save();
}

bool glassbg_pick_random(void) {
	if (!random_mode || !card_root[0]) {
		return false;
	}
	char names[64][GLASSBG_NAME_MAX + 1];
	int count = glassbg_list(names, 64);
	if (count <= 0) {
		return false;
	}
	const char *cur = glassbg_current_name();
	int start = (int)((unsigned)rand() % (unsigned)count);
	int chosen = start;
	if (count >= 2 && cur && cur[0] && strcmp(names[chosen], cur) == 0) {
		chosen = (chosen + 1) % count;
	}
	char rel[GLASSBG_PATH_MAX];
	snprintf(rel, sizeof(rel), "%s/%s", DIR_NAME, names[chosen]);
	char full[1024];
	snprintf(full, sizeof(full), "%s/%s", card_root, rel);
	lv_display_t *disp = lv_display_get_default();
	int w = disp ? (int)lv_display_get_horizontal_resolution(disp) : bp_screen_w();
	int h = disp ? (int)lv_display_get_vertical_resolution(disp) : bp_screen_h();
	if (w <= 0) w = bp_screen_w();
	if (h <= 0) h = bp_screen_h();
	uint8_t *px = glassbg_decode_file(full, w, h);
	if (!px) {
		return false;
	}
	set_custom(px, w, h);
	snprintf(wallpaper_path, sizeof(wallpaper_path), "%s", rel);
	crop_fit = GLASSBG_FIT_COVER;
	crop_zoom = 100;
	crop_pan_x = 0;
	crop_pan_y = 0;
	pending = false;
	return true;
}
