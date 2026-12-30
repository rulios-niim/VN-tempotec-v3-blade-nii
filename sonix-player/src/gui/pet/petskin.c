#include "petskin.h"

#include "pikachu.h"
#include "src/system/core/config.h"
#include "src/system/core/respath.h"
#include "src/system/image/stb_image_decl.h"

#include <ctype.h>
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define PETS_DIR "Pets"
#define PET_EXPORT_MARKER ".v3_pets_synced_v5"
#define PET_DEFAULT_W PIKACHU_COLS // 37
#define PET_DEFAULT_H PIKACHU_ROWS // 40
#define PET_MAX_GRID 96
#define PET_MAX_PNG_DIM 280
#define PET_HD_AUTO_THRESHOLD 80

#ifdef HOST_BUILD
#define PET_PACK_FALLBACK "assets/pets/sd_pack/Pets"
#else
#define PET_PACK_FALLBACK SONIX_RESOURCE_DIR "/pets/sd_pack/Pets"
#endif

// ---------------------------------------------------------------------------
// Zero-ROM / Multi-frame animated SD pet engine
//
// Only the currently selected pet's tiny native frames (e.g. 48x48x4 = 9 KB/frame)
// plus a single scaled ARGB8888 output buffer live in heap RAM while the Pet
// screen is open. Leaving the Pet screen calls petskin_unload() and returns all
// heap memory to the audio player immediately.
// ---------------------------------------------------------------------------
typedef struct {
	char id[PETSKIN_ID_MAX];
	char label[PETSKIN_LABEL_MAX];
	char dir_path[340];
	char path[384]; // pet.ini or primary sprite PNG
	bool is_png;
} petskin_entry_t;

typedef struct {
	int w;
	int h;
	uint8_t *bgra;        // native w*h*4 pixels (NULL for lazy_hd frames)
	char src_path[384];   // source PNG path for on-demand HD decoding
	int crop_x;
	int crop_w;
	int crop_h;
	bool lazy_hd;
} native_frame_t;

static char sd_root_buf[256];
static petskin_entry_t entries[PETSKIN_MAX];
static int entry_count;
static char active_id[PETSKIN_ID_MAX] = "pikachu";

// Active skin metadata from optional pet.ini
static int cur_mode_pref = -1; // -1=auto, 0=pixel, 1=hd
static int cur_custom_max_h;   // 0=default
static int cur_custom_scale;   // 0=default
static bool cur_is_hd;

// Active skin native animation frames (freed completely on petskin_unload()).
static native_frame_t anim_frames[PETSKIN_ANIM_COUNT][PETSKIN_MAX_FRAMES];
static int anim_counts[PETSKIN_ANIM_COUNT];
static int cur_native_w = PET_DEFAULT_W;
static int cur_native_h = PET_DEFAULT_H;
static char loaded_native_id[PETSKIN_ID_MAX];

// Single scaled output buffer for the currently displayed frame.
static uint8_t *active_buf;
static int active_buf_w;
static int active_buf_h;
static int active_scale;
static int active_anim = -1;
static int active_frame_idx = -1;
static bool active_flip_x;
static char active_loaded_id[PETSKIN_ID_MAX];
static lv_image_dsc_t active_dsc;

static const char *const ANIM_NAMES[PETSKIN_ANIM_COUNT] = {
	"idle",
	"walk",
	"happy",
	"sleep",
};

static void free_native_frames(void) {
	for (int a = 0; a < PETSKIN_ANIM_COUNT; a++) {
		for (int f = 0; f < PETSKIN_MAX_FRAMES; f++) {
			free(anim_frames[a][f].bgra);
			memset(&anim_frames[a][f], 0, sizeof(anim_frames[a][f]));
		}
		anim_counts[a] = 0;
	}
	cur_is_hd = false;
	cur_mode_pref = -1;
	cur_custom_max_h = 0;
	cur_custom_scale = 0;
	loaded_native_id[0] = '\0';
}

void petskin_unload(void) {
	free_native_frames();
	free(active_buf);
	active_buf = NULL;
	active_buf_w = 0;
	active_buf_h = 0;
	active_scale = 0;
	active_anim = -1;
	active_frame_idx = -1;
	active_flip_x = false;
	active_loaded_id[0] = '\0';
}

static int clamp_scale(int k) {
	if (k < 1) return 1;
	if (k > 6) return 6;
	return k;
}

static bool alloc_active_buf(int out_w, int out_h) {
	if (out_w <= 0 || out_h <= 0) return false;
	size_t bytes = (size_t)out_w * (size_t)out_h * 4;
	if (active_buf && active_buf_w == out_w && active_buf_h == out_h) {
		return true;
	}
	free(active_buf);
	active_buf = calloc(1, bytes);
	if (!active_buf) {
		active_buf_w = 0;
		active_buf_h = 0;
		active_scale = 0;
		active_anim = -1;
		active_frame_idx = -1;
		active_loaded_id[0] = '\0';
		return false;
	}
	active_buf_w = out_w;
	active_buf_h = out_h;
	memset(&active_dsc, 0, sizeof(active_dsc));
	active_dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
	active_dsc.header.cf = LV_COLOR_FORMAT_ARGB8888;
	active_dsc.header.w = (uint32_t)out_w;
	active_dsc.header.h = (uint32_t)out_h;
	active_dsc.header.stride = (uint32_t)(out_w * 4);
	active_dsc.data_size = (uint32_t)bytes;
	active_dsc.data = active_buf;
	return true;
}

static void trim_line(char *s) {
	size_t n = strlen(s);
	while (n > 0 && (s[n - 1] == '\r' || s[n - 1] == '\n' || s[n - 1] == ' ' || s[n - 1] == '\t')) {
		s[--n] = '\0';
	}
}

// Parses section header like "[art]", "[art_idle_0]", "[art_walk_1]", etc.
// Returns true if it is an art section and sets *out_anim and *out_idx.
static bool parse_art_section(const char *line, int *out_anim, int *out_idx) {
	if (strcasecmp(line, "[art]") == 0) {
		*out_anim = PETSKIN_ANIM_IDLE;
		*out_idx = 0;
		return true;
	}
	if (strncasecmp(line, "[art_", 5) != 0) return false;
	size_t len = strlen(line);
	if (len < 8 || line[len - 1] != ']') return false;
	char inner[48];
	size_t ilen = len - 6;
	if (ilen >= sizeof(inner)) return false;
	memcpy(inner, line + 5, ilen);
	inner[ilen] = '\0';

	char *us = strrchr(inner, '_');
	if (!us || !isdigit((unsigned char)us[1]) || us[2] != '\0') return false;
	int idx = us[1] - '0';
	if (idx < 0 || idx >= PETSKIN_MAX_FRAMES) return false;
	*us = '\0';

	for (int a = 0; a < PETSKIN_ANIM_COUNT; a++) {
		if (strcasecmp(inner, ANIM_NAMES[a]) == 0) {
			*out_anim = a;
			*out_idx = idx;
			return true;
		}
	}
	return false;
}

static bool commit_ini_frame(int anim, int idx, const uint32_t palette[128],
							 char grid[PET_MAX_GRID][PET_MAX_GRID + 1],
							 int art_cols, int art_rows) {
	if (anim < 0 || anim >= PETSKIN_ANIM_COUNT || idx < 0 || idx >= PETSKIN_MAX_FRAMES) return false;
	if (art_cols <= 0 || art_rows <= 0) return false;
	if (art_cols > PET_MAX_GRID) art_cols = PET_MAX_GRID;
	if (art_rows > PET_MAX_GRID) art_rows = PET_MAX_GRID;

	size_t bytes = (size_t)art_cols * (size_t)art_rows * 4;
	uint8_t *buf = calloc(1, bytes);
	if (!buf) return false;

	for (int ry = 0; ry < art_rows; ry++) {
		for (int rx = 0; rx < art_cols; rx++) {
			unsigned char ch = (unsigned char)grid[ry][rx];
			uint32_t col = (ch < 128) ? palette[ch] : 0x1000000;
			uint8_t *p = buf + ((size_t)ry * (size_t)art_cols + (size_t)rx) * 4;
			if (col <= 0xFFFFFF) {
				p[0] = (uint8_t)(col & 0xFF);         // B
				p[1] = (uint8_t)((col >> 8) & 0xFF);  // G
				p[2] = (uint8_t)((col >> 16) & 0xFF); // R
				p[3] = 0xFF;                          // A
			}
		}
	}

	free(anim_frames[anim][idx].bgra);
	anim_frames[anim][idx].bgra = buf;
	anim_frames[anim][idx].w = art_cols;
	anim_frames[anim][idx].h = art_rows;
	if (idx + 1 > anim_counts[anim]) anim_counts[anim] = idx + 1;
	return true;
}

static bool load_pet_ini_frames(const char *path) {
	FILE *f = fopen(path, "r");
	if (!f) return false;

	free_native_frames();

	uint32_t palette[128];
	for (int i = 0; i < 128; i++) palette[i] = 0x1000000;

	char grid[PET_MAX_GRID][PET_MAX_GRID + 1];
	memset(grid, '_', sizeof(grid));
	for (int r = 0; r < PET_MAX_GRID; r++) grid[r][PET_MAX_GRID] = '\0';

	int section = 0; // 0=root, 1=palette, 2=art
	int cur_anim = -1;
	int cur_idx = -1;
	int art_row = 0;
	int art_cols = 0;
	int max_w = 0;
	int max_h = 0;
	bool any = false;

	char line[256];
	while (fgets(line, sizeof(line), f)) {
		trim_line(line);
		if (!line[0] || line[0] == ';' || line[0] == '#') continue;
		if (line[0] == '[') {
			if (section == 2 && art_row > 0) {
				if (commit_ini_frame(cur_anim, cur_idx, palette, grid, art_cols, art_row)) {
					if (art_cols > max_w) max_w = art_cols;
					if (art_row > max_h) max_h = art_row;
					any = true;
				}
			}
			int na = -1, ni = -1;
			if (strcasecmp(line, "[palette]") == 0) {
				section = 1;
			} else if (parse_art_section(line, &na, &ni)) {
				section = 2;
				cur_anim = na;
				cur_idx = ni;
				art_row = 0;
				art_cols = 0;
				memset(grid, '_', sizeof(grid));
				for (int r = 0; r < PET_MAX_GRID; r++) grid[r][PET_MAX_GRID] = '\0';
			} else {
				section = 0;
			}
			continue;
		}
		if (section == 1) {
			if (line[1] == '=') {
				unsigned char key = (unsigned char)line[0];
				const char *val = line + 2;
				while (*val == ' ' || *val == '\t') val++;
				if (*val == '#') val++;
				if (strcasecmp(val, "none") == 0 || strcasecmp(val, "transparent") == 0) {
					if (key < 128) palette[key] = 0x1000000;
				} else {
					unsigned int hex = 0;
					if (sscanf(val, "%x", &hex) == 1 && key < 128) {
						palette[key] = hex & 0xFFFFFF;
					}
				}
			}
		} else if (section == 2 && art_row < PET_MAX_GRID) {
			int len = (int)strlen(line);
			if (len > PET_MAX_GRID) len = PET_MAX_GRID;
			for (int c = 0; c < len; c++) {
				grid[art_row][c] = line[c];
			}
			if (len > art_cols) art_cols = len;
			art_row++;
		}
	}
	if (section == 2 && art_row > 0) {
		if (commit_ini_frame(cur_anim, cur_idx, palette, grid, art_cols, art_row)) {
			if (art_cols > max_w) max_w = art_cols;
			if (art_row > max_h) max_h = art_row;
			any = true;
		}
	}
	fclose(f);

	if (!any || max_w <= 0 || max_h <= 0) {
		free_native_frames();
		return false;
	}

	// Compact sparse frame slots in case a user defined e.g. [art_idle_0] and [art_idle_2].
	for (int a = 0; a < PETSKIN_ANIM_COUNT; a++) {
		int dst = 0;
		for (int f_i = 0; f_i < PETSKIN_MAX_FRAMES; f_i++) {
			if (anim_frames[a][f_i].bgra) {
				if (dst != f_i) {
					anim_frames[a][dst] = anim_frames[a][f_i];
					anim_frames[a][f_i].bgra = NULL;
					anim_frames[a][f_i].w = 0;
					anim_frames[a][f_i].h = 0;
				}
				dst++;
			}
		}
		anim_counts[a] = dst;
	}

	cur_native_w = max_w;
	cur_native_h = max_h;
	return true;
}

static uint8_t *load_png_rgba(const char *path, int *out_w, int *out_h) {
	FILE *fp = fopen(path, "rb");
	if (!fp) return NULL;
	if (fseek(fp, 0, SEEK_END) != 0) {
		fclose(fp);
		return NULL;
	}
	long raw_sz = ftell(fp);
	if (raw_sz <= 0 || raw_sz > 4 * 1024 * 1024 || fseek(fp, 0, SEEK_SET) != 0) {
		fclose(fp);
		return NULL;
	}
	unsigned char *raw = malloc((size_t)raw_sz);
	if (!raw) {
		fclose(fp);
		return NULL;
	}
	size_t got = fread(raw, 1, (size_t)raw_sz, fp);
	fclose(fp);
	if (got != (size_t)raw_sz) {
		free(raw);
		return NULL;
	}
	int w = 0, h = 0, ch = 0;
	unsigned char *rgba = stbi_load_from_memory(raw, (int)raw_sz, &w, &h, &ch, 4);
	free(raw);
	if (!rgba || w <= 0 || h <= 0) {
		if (rgba) stbi_image_free(rgba);
		return NULL;
	}
	*out_w = w;
	*out_h = h;
	return rgba;
}

static void read_ini_meta(const char *path, int *mode_pref, int *max_h, int *scale_pref) {
	*mode_pref = -1;
	*max_h = 0;
	*scale_pref = 0;
	FILE *f = fopen(path, "r");
	if (!f) return;
	char line[128];
	while (fgets(line, sizeof(line), f)) {
		trim_line(line);
		if (line[0] == '[') break;
		if (strncasecmp(line, "mode=", 5) == 0) {
			const char *v = line + 5;
			while (*v == ' ' || *v == '\t') v++;
			if (strcasecmp(v, "hd") == 0) *mode_pref = (int)PETSKIN_MODE_HD;
			else if (strcasecmp(v, "pixel") == 0) *mode_pref = (int)PETSKIN_MODE_PIXEL;
			else *mode_pref = -1;
		} else if (strncasecmp(line, "max_h=", 6) == 0) {
			int mh = atoi(line + 6);
			if (mh >= 64 && mh <= PET_MAX_PNG_DIM) *max_h = mh;
		} else if (strncasecmp(line, "scale=", 6) == 0) {
			int sc = atoi(line + 6);
			if (sc >= 1 && sc <= 6) *scale_pref = sc;
		}
	}
	fclose(f);
}

static bool store_png_rect_frame(int anim, int idx, const char *src_path, const uint8_t *rgba,
								 int sheet_w, int x0, int frame_w, int frame_h, bool force_hd) {
	if (anim < 0 || anim >= PETSKIN_ANIM_COUNT || idx < 0 || idx >= PETSKIN_MAX_FRAMES) return false;
	if (frame_w <= 0 || frame_h <= 0) return false;

	bool use_hd = force_hd || (cur_mode_pref == (int)PETSKIN_MODE_HD) ||
				  (cur_mode_pref < 0 && (frame_w > PET_HD_AUTO_THRESHOLD || frame_h > PET_HD_AUTO_THRESHOLD));

	native_frame_t *nf = &anim_frames[anim][idx];
	free(nf->bgra);
	memset(nf, 0, sizeof(*nf));

	if (use_hd && src_path && src_path[0]) {
		// Clamp stored logical dimensions to PET_MAX_PNG_DIM while keeping exact crop info
		// for direct on-demand decoding from disk (zero idle RAM for inactive frames).
		int dw = frame_w;
		int dh = frame_h;
		if (dw > PET_MAX_PNG_DIM || dh > PET_MAX_PNG_DIM) {
			if (dw >= dh) {
				dh = dh * PET_MAX_PNG_DIM / dw;
				dw = PET_MAX_PNG_DIM;
			} else {
				dw = dw * PET_MAX_PNG_DIM / dh;
				dh = PET_MAX_PNG_DIM;
			}
			if (dw < 1) dw = 1;
			if (dh < 1) dh = 1;
		}
		nf->w = dw;
		nf->h = dh;
		nf->crop_x = x0;
		nf->crop_w = frame_w;
		nf->crop_h = frame_h;
		nf->lazy_hd = true;
		snprintf(nf->src_path, sizeof(nf->src_path), "%s", src_path);
		cur_is_hd = true;
		if (idx + 1 > anim_counts[anim]) anim_counts[anim] = idx + 1;
		return true;
	}

	// Classic crisp pixel mode: store compact frame (<= 96x96) in RAM.
	int dw = frame_w;
	int dh = frame_h;
	int cap = PET_MAX_GRID;
	if (dw > cap || dh > cap) {
		if (dw >= dh) {
			dh = dh * cap / dw;
			dw = cap;
		} else {
			dw = dw * cap / dh;
			dh = cap;
		}
		if (dw < 1) dw = 1;
		if (dh < 1) dh = 1;
	}

	uint8_t *bgra = malloc((size_t)dw * (size_t)dh * 4);
	if (!bgra) return false;
	for (int dy = 0; dy < dh; dy++) {
		int sy = dy * frame_h / dh;
		for (int dx = 0; dx < dw; dx++) {
			int sx = x0 + (dx * frame_w / dw);
			const uint8_t *s = rgba + ((size_t)sy * (size_t)sheet_w + (size_t)sx) * 4;
			uint8_t *d = bgra + ((size_t)dy * (size_t)dw + (size_t)dx) * 4;
			d[0] = s[2]; // B
			d[1] = s[1]; // G
			d[2] = s[0]; // R
			d[3] = s[3]; // A
		}
	}

	nf->bgra = bgra;
	nf->w = dw;
	nf->h = dh;
	nf->lazy_hd = false;
	if (idx + 1 > anim_counts[anim]) anim_counts[anim] = idx + 1;
	return true;
}

static bool load_png_sheet_into_anim(const char *path, int anim) {
	int w = 0, h = 0;
	uint8_t *rgba = load_png_rgba(path, &w, &h);
	if (!rgba) return false;

	int n_frames = 1;
	if (w >= h * 2) {
		n_frames = w / h;
		if (n_frames > PETSKIN_MAX_FRAMES) n_frames = PETSKIN_MAX_FRAMES;
	}
	int fw = w / n_frames;
	bool force_hd = (cur_mode_pref == (int)PETSKIN_MODE_HD) ||
					(cur_mode_pref < 0 && (fw > PET_HD_AUTO_THRESHOLD || h > PET_HD_AUTO_THRESHOLD));
	bool ok = false;
	for (int i = 0; i < n_frames; i++) {
		if (store_png_rect_frame(anim, i, path, rgba, w, i * fw, fw, h, force_hd)) {
			ok = true;
		}
	}
	stbi_image_free(rgba);
	return ok;
}

static bool load_pet_png_dir(const char *dir_path) {
	free_native_frames();
	char meta_ini[420];
	snprintf(meta_ini, sizeof(meta_ini), "%s/pet.ini", dir_path);
	if (access(meta_ini, R_OK) == 0) {
		read_ini_meta(meta_ini, &cur_mode_pref, &cur_custom_max_h, &cur_custom_scale);
	}
	bool any = false;
	int max_w = 0, max_h = 0;

	for (int a = 0; a < PETSKIN_ANIM_COUNT; a++) {
		// 1) Try numbered frames: <anim>_0.png .. <anim>_3.png
		int found_num = 0;
		for (int i = 0; i < PETSKIN_MAX_FRAMES; i++) {
			char fp[420];
			snprintf(fp, sizeof(fp), "%s/%s_%d.png", dir_path, ANIM_NAMES[a], i);
			if (access(fp, R_OK) != 0) continue;
			int w = 0, h = 0;
			uint8_t *rgba = load_png_rgba(fp, &w, &h);
			if (rgba) {
				bool force_hd = (cur_mode_pref == (int)PETSKIN_MODE_HD) ||
								(cur_mode_pref < 0 && (w > PET_HD_AUTO_THRESHOLD || h > PET_HD_AUTO_THRESHOLD));
				if (store_png_rect_frame(a, found_num, fp, rgba, w, 0, w, h, force_hd)) {
					found_num++;
					any = true;
				}
				stbi_image_free(rgba);
			}
		}
		if (found_num > 0) continue;

		// 2) Try single PNG or horizontal sprite strip: <anim>.png
		char sp[420];
		snprintf(sp, sizeof(sp), "%s/%s.png", dir_path, ANIM_NAMES[a]);
		if (access(sp, R_OK) == 0 && load_png_sheet_into_anim(sp, a)) {
			any = true;
		}
	}

	// 3) Fallback legacy sprite.png -> IDLE
	if (anim_counts[PETSKIN_ANIM_IDLE] == 0) {
		char leg[420];
		snprintf(leg, sizeof(leg), "%s/sprite.png", dir_path);
		if (access(leg, R_OK) == 0 && load_png_sheet_into_anim(leg, PETSKIN_ANIM_IDLE)) {
			any = true;
		}
	}

	if (!any) {
		free_native_frames();
		return false;
	}

	for (int a = 0; a < PETSKIN_ANIM_COUNT; a++) {
		for (int i = 0; i < anim_counts[a]; i++) {
			if (anim_frames[a][i].w > max_w) max_w = anim_frames[a][i].w;
			if (anim_frames[a][i].h > max_h) max_h = anim_frames[a][i].h;
		}
	}
	cur_native_w = max_w > 0 ? max_w : PET_DEFAULT_W;
	cur_native_h = max_h > 0 ? max_h : PET_DEFAULT_H;
	return true;
}

static bool load_pikachu_flash_native(void) {
	free_native_frames();
	const int src_w = (int)pikachu_2x.header.w;
	const int src_h = (int)pikachu_2x.header.h;
	const uint8_t *src = pikachu_2x.data;
	if (!src || src_w <= 0 || src_h <= 0) return false;

	const int w = PET_DEFAULT_W;
	const int h = PET_DEFAULT_H;
	uint8_t *bgra = malloc((size_t)w * (size_t)h * 4);
	if (!bgra) return false;
	for (int y = 0; y < h; y++) {
		int sy = y * src_h / h;
		for (int x = 0; x < w; x++) {
			int sx = x * src_w / w;
			const uint8_t *s = src + ((size_t)sy * (size_t)src_w + (size_t)sx) * 4;
			uint8_t *d = bgra + ((size_t)y * (size_t)w + (size_t)x) * 4;
			d[0] = s[0];
			d[1] = s[1];
			d[2] = s[2];
			d[3] = s[3];
		}
	}
	anim_frames[PETSKIN_ANIM_IDLE][0].bgra = bgra;
	anim_frames[PETSKIN_ANIM_IDLE][0].w = w;
	anim_frames[PETSKIN_ANIM_IDLE][0].h = h;
	anim_counts[PETSKIN_ANIM_IDLE] = 1;
	cur_native_w = w;
	cur_native_h = h;
	return true;
}

static void read_ini_name(const char *path, char *out, size_t out_sz) {
	FILE *f = fopen(path, "r");
	if (!f) return;
	char line[128];
	while (fgets(line, sizeof(line), f)) {
		trim_line(line);
		if (line[0] == '[') break;
		if (strncasecmp(line, "name=", 5) == 0) {
			const char *v = line + 5;
			while (*v == ' ' || *v == '\t') v++;
			if (*v && out_sz > 0) snprintf(out, out_sz, "%.*s", (int)(out_sz - 1), v);
			break;
		}
	}
	fclose(f);
}

static bool copy_file_simple(const char *src, const char *dst) {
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

static int copy_dir_recursive(const char *src_dir, const char *dst_dir, bool force) {
	DIR *d = opendir(src_dir);
	if (!d) return -1;
	mkdir(dst_dir, 0755);
	int copied = 0;
	struct dirent *ent;
	while ((ent = readdir(d)) != NULL) {
		if (ent->d_name[0] == '.') continue;
		char sp[512], dp[512];
		int sn = snprintf(sp, sizeof(sp), "%s/%s", src_dir, ent->d_name);
		int dn = snprintf(dp, sizeof(dp), "%s/%s", dst_dir, ent->d_name);
		if (sn <= 0 || (size_t)sn >= sizeof(sp) || dn <= 0 || (size_t)dn >= sizeof(dp)) continue;
		struct stat st;
		if (stat(sp, &st) != 0) continue;
		if (S_ISDIR(st.st_mode)) {
			int sub = copy_dir_recursive(sp, dp, force);
			if (sub > 0) copied += sub;
		} else if (S_ISREG(st.st_mode)) {
			if (!force && access(dp, F_OK) == 0) continue;
			if (copy_file_simple(sp, dp)) copied++;
		}
	}
	closedir(d);
	return copied;
}

int petskin_export_samples(bool force) {
	if (!sd_root_buf[0]) return -1;

	char pets_dir[320], bg_dir[340];
	snprintf(pets_dir, sizeof(pets_dir), "%s/" PETS_DIR, sd_root_buf);
	mkdir(pets_dir, 0755);
	snprintf(bg_dir, sizeof(bg_dir), "%s/bg", pets_dir);
	mkdir(bg_dir, 0755);

	char marker[360];
	snprintf(marker, sizeof(marker), "%s/" PET_EXPORT_MARKER, pets_dir);
	if (!force && access(marker, F_OK) == 0) {
		return 0;
	}

	// Marker absent (or forced): update bundled sample pets cleanly without touching user custom folders.
	const char *pack_dirs[] = {
		SONIX_RESOURCE_DIR "/pets/sd_pack/Pets",
		PET_PACK_FALLBACK,
		NULL,
	};
	int written = 0;
	for (int i = 0; pack_dirs[i]; i++) {
		int c = copy_dir_recursive(pack_dirs[i], pets_dir, true);
		if (c >= 0) {
			written = c;
			break;
		}
	}

	FILE *mf = fopen(marker, "wb");
	if (mf) {
		fputs("ok\n", mf);
		fclose(mf);
	}
	return written;
}

static void add_builtin_pikachu(void) {
	entry_count = 0;
	snprintf(entries[0].id, sizeof(entries[0].id), "pikachu");
	snprintf(entries[0].label, sizeof(entries[0].label), "Pikachu");
	entries[0].dir_path[0] = '\0';
	entries[0].path[0] = '\0';
	entries[0].is_png = false;
	if (sd_root_buf[0]) {
		char sd_dir[340], sd_pika[384];
		snprintf(sd_dir, sizeof(sd_dir), "%s/" PETS_DIR "/pikachu", sd_root_buf);
		snprintf(sd_pika, sizeof(sd_pika), "%s/pet.ini", sd_dir);
		if (access(sd_pika, R_OK) == 0) {
			snprintf(entries[0].dir_path, sizeof(entries[0].dir_path), "%s", sd_dir);
			snprintf(entries[0].path, sizeof(entries[0].path), "%s", sd_pika);
			read_ini_name(sd_pika, entries[0].label, sizeof(entries[0].label));
		}
	}
	entry_count = 1;
}

void petskin_rescan(void) {
	add_builtin_pikachu();
	if (!sd_root_buf[0]) return;

	char dir_path[320];
	snprintf(dir_path, sizeof(dir_path), "%s/" PETS_DIR, sd_root_buf);
	DIR *dir = opendir(dir_path);
	if (!dir) return;

	struct dirent *ent;
	while ((ent = readdir(dir)) != NULL && entry_count < PETSKIN_MAX) {
		if (ent->d_name[0] == '.') continue;
		if (strcasecmp(ent->d_name, "bg") == 0) continue;
		if (strcasecmp(ent->d_name, "pikachu") == 0) continue; // handled as slot 0

		char sub[340];
		int sn = snprintf(sub, sizeof(sub), "%s/%s", dir_path, ent->d_name);
		if (sn <= 0 || (size_t)sn >= sizeof(sub)) continue;
		struct stat st;
		if (stat(sub, &st) != 0 || !S_ISDIR(st.st_mode)) continue;

		char ini[384], png[384], idle_png[384], idle0_png[384];
		snprintf(ini, sizeof(ini), "%s/pet.ini", sub);
		snprintf(png, sizeof(png), "%s/sprite.png", sub);
		snprintf(idle_png, sizeof(idle_png), "%s/idle.png", sub);
		snprintf(idle0_png, sizeof(idle0_png), "%s/idle_0.png", sub);

		bool has_ini = (access(ini, R_OK) == 0);
		bool has_png = (access(png, R_OK) == 0) || (access(idle_png, R_OK) == 0) || (access(idle0_png, R_OK) == 0);
		if (!has_ini && !has_png) continue;

		petskin_entry_t *dst = &entries[entry_count++];
		snprintf(dst->id, sizeof(dst->id), "sd:%.44s", ent->d_name);
		snprintf(dst->label, sizeof(dst->label), "%.47s", ent->d_name);
		snprintf(dst->dir_path, sizeof(dst->dir_path), "%s", sub);
		if (has_png) {
			snprintf(dst->path, sizeof(dst->path), "%s",
					 (access(idle_png, R_OK) == 0) ? idle_png :
					 (access(idle0_png, R_OK) == 0) ? idle0_png : png);
			dst->is_png = true;
			if (has_ini) read_ini_name(ini, dst->label, sizeof(dst->label));
		} else {
			snprintf(dst->path, sizeof(dst->path), "%s", ini);
			dst->is_png = false;
			read_ini_name(ini, dst->label, sizeof(dst->label));
		}
	}
	closedir(dir);

	// Sort SD pets alphabetically (keeping Pikachu first at index 0).
	for (int i = 2; i < entry_count; i++) {
		petskin_entry_t tmp = entries[i];
		int j = i - 1;
		while (j >= 1 && strcasecmp(entries[j].label, tmp.label) > 0) {
			entries[j + 1] = entries[j];
			j--;
		}
		entries[j + 1] = tmp;
	}
}

static const petskin_entry_t *find_entry(const char *id) {
	if (!id || !id[0]) return NULL;
	for (int i = 0; i < entry_count; i++) {
		if (strcmp(entries[i].id, id) == 0) return &entries[i];
	}
	if (strcmp(id, "doraemon") == 0) {
		for (int i = 0; i < entry_count; i++) {
			if (strcasecmp(entries[i].id, "sd:doraemon") == 0) return &entries[i];
		}
	}
	return NULL;
}

static void ensure_native_loaded(void) {
	if (strcmp(loaded_native_id, active_id) == 0 && anim_counts[PETSKIN_ANIM_IDLE] > 0) {
		return;
	}
	const petskin_entry_t *e = find_entry(active_id);
	bool ok = false;
	if (e && e->path[0]) {
		if (e->is_png && e->dir_path[0]) {
			ok = load_pet_png_dir(e->dir_path);
		} else {
			ok = load_pet_ini_frames(e->path);
		}
	}
	if (!ok) {
		load_pikachu_flash_native();
	}
	snprintf(loaded_native_id, sizeof(loaded_native_id), "%s", active_id);
	active_anim = -1;
	active_frame_idx = -1;
	active_loaded_id[0] = '\0';
}

void petskin_init(const char *sd_root) {
	snprintf(sd_root_buf, sizeof(sd_root_buf), "%s", sd_root ? sd_root : "");
	petskin_export_samples(false);
	petskin_rescan();
	const char *saved = config_get("pet", "skin", "pikachu");
	const petskin_entry_t *e = find_entry(saved);
	snprintf(active_id, sizeof(active_id), "%s", e ? e->id : "pikachu");
}

int petskin_count(void) {
	if (entry_count == 0) add_builtin_pikachu();
	return entry_count;
}

const char *petskin_id(int index) {
	return (index >= 0 && index < entry_count) ? entries[index].id : "pikachu";
}

const char *petskin_label(int index) {
	return (index >= 0 && index < entry_count) ? entries[index].label : "Pikachu";
}

const char *petskin_active_id(void) { return active_id; }

bool petskin_is_pikachu(void) { return strcmp(active_id, "pikachu") == 0; }

bool petskin_is_hd(void) {
	ensure_native_loaded();
	return cur_is_hd;
}

int petskin_native_w(void) {
	ensure_native_loaded();
	return cur_native_w;
}

int petskin_native_h(void) {
	ensure_native_loaded();
	return cur_native_h;
}

int petskin_frame_count(petskin_anim_t anim) {
	ensure_native_loaded();
	if (anim < 0 || anim >= PETSKIN_ANIM_COUNT) return 0;
	return anim_counts[anim];
}

bool petskin_select(const char *id) {
	if (!id || !id[0]) return false;
	const petskin_entry_t *e = find_entry(id);
	const char *next_id = e ? e->id : "pikachu";
	if (strcmp(next_id, active_id) != 0) {
		petskin_unload();
		snprintf(active_id, sizeof(active_id), "%s", next_id);
	}
	config_set("pet", "skin", active_id);
	config_save();
	return true;
}

void petskin_display_size(int size_mode, bool large_screen, bool is_baby,
						  int *out_w, int *out_h, int *out_k) {
	ensure_native_loaded();
	int nw = cur_native_w > 0 ? cur_native_w : PET_DEFAULT_W;
	int nh = cur_native_h > 0 ? cur_native_h : PET_DEFAULT_H;

	if (cur_is_hd) {
		int target_h;
		if (!large_screen) {
			target_h = (size_mode == 0) ? 96 : (size_mode == 2) ? 144 : 120;
		} else {
			target_h = (size_mode == 0) ? 144 : (size_mode == 2) ? 240 : 196;
		}
		if (cur_custom_max_h > 0 && target_h > cur_custom_max_h) {
			target_h = cur_custom_max_h;
		}
		// Avoid upscaling HD PNGs past their crisp native height.
		if (nh < target_h) target_h = nh;
		int target_w = nw * target_h / nh;
		if (target_w > 260) {
			target_w = 260;
			target_h = nh * target_w / nw;
		}
		if (target_w < 1) target_w = 1;
		if (target_h < 1) target_h = 1;
		if (out_w) *out_w = target_w;
		if (out_h) *out_h = target_h;
		if (out_k) *out_k = 1;
		return;
	}

	int k;
	if (cur_custom_scale > 0) {
		k = cur_custom_scale;
	} else if (!large_screen) {
		k = (nh >= 64) ? 1 : (is_baby ? 2 : 3);
	} else if (nh >= 64) {
		k = (size_mode == 0) ? 1 : (size_mode == 2) ? 3 : 2;
	} else if (nh >= 44) {
		k = (size_mode == 0) ? 2 : (size_mode == 2) ? 4 : 3;
	} else {
		k = (size_mode == 0) ? 3 : (size_mode == 2) ? 5 : 4;
	}
	k = clamp_scale(k);
	if (out_w) *out_w = nw * k;
	if (out_h) *out_h = nh * k;
	if (out_k) *out_k = k;
}

static void render_hd_resample(uint8_t *dst, int out_w, int out_h,
							   const uint8_t *rgba, int sheet_w,
							   int crop_x, int crop_w, int crop_h, bool flip_x) {
	if (out_w == crop_w && out_h == crop_h) {
		// Exact 1:1 native copy: zero quality loss!
		for (int y = 0; y < out_h; y++) {
			uint8_t *row = dst + (size_t)y * (size_t)out_w * 4;
			for (int x = 0; x < out_w; x++) {
				int sx = crop_x + (flip_x ? (crop_w - 1 - x) : x);
				const uint8_t *s = rgba + ((size_t)y * (size_t)sheet_w + (size_t)sx) * 4;
				uint8_t *p = row + (size_t)x * 4;
				p[0] = s[2];
				p[1] = s[1];
				p[2] = s[0];
				p[3] = s[3];
			}
		}
		return;
	}

	// Clean bilinear resampling with alpha weighting for non-1:1 HD sizes.
	for (int dy = 0; dy < out_h; dy++) {
		float fy = ((float)dy + 0.5f) * (float)crop_h / (float)out_h - 0.5f;
		if (fy < 0.0f) fy = 0.0f;
		int y0 = (int)fy;
		int y1 = (y0 + 1 < crop_h) ? y0 + 1 : y0;
		float wy = fy - (float)y0;
		uint8_t *row = dst + (size_t)dy * (size_t)out_w * 4;

		for (int dx = 0; dx < out_w; dx++) {
			float fx = ((float)dx + 0.5f) * (float)crop_w / (float)out_w - 0.5f;
			if (fx < 0.0f) fx = 0.0f;
			if (flip_x) fx = (float)(crop_w - 1) - fx;
			if (fx < 0.0f) fx = 0.0f;
			int x0 = (int)fx;
			int x1 = (x0 + 1 < crop_w) ? x0 + 1 : x0;
			float wx = fx - (float)x0;

			const uint8_t *p00 = rgba + ((size_t)y0 * (size_t)sheet_w + (size_t)(crop_x + x0)) * 4;
			const uint8_t *p10 = rgba + ((size_t)y0 * (size_t)sheet_w + (size_t)(crop_x + x1)) * 4;
			const uint8_t *p01 = rgba + ((size_t)y1 * (size_t)sheet_w + (size_t)(crop_x + x0)) * 4;
			const uint8_t *p11 = rgba + ((size_t)y1 * (size_t)sheet_w + (size_t)(crop_x + x1)) * 4;

			float w00 = (1.0f - wx) * (1.0f - wy);
			float w10 = wx * (1.0f - wy);
			float w01 = (1.0f - wx) * wy;
			float w11 = wx * wy;

			float a = w00 * p00[3] + w10 * p10[3] + w01 * p01[3] + w11 * p11[3];
			uint8_t *p = row + (size_t)dx * 4;
			if (a < 1.0f) {
				p[0] = p[1] = p[2] = p[3] = 0;
			} else {
				float wa00 = w00 * p00[3], wa10 = w10 * p10[3];
				float wa01 = w01 * p01[3], wa11 = w11 * p11[3];
				float r = (wa00 * p00[0] + wa10 * p10[0] + wa01 * p01[0] + wa11 * p11[0]) / a;
				float g = (wa00 * p00[1] + wa10 * p10[1] + wa01 * p01[1] + wa11 * p11[1]) / a;
				float b = (wa00 * p00[2] + wa10 * p10[2] + wa01 * p01[2] + wa11 * p11[2]) / a;
				p[0] = (uint8_t)(b > 255.0f ? 255 : b);
				p[1] = (uint8_t)(g > 255.0f ? 255 : g);
				p[2] = (uint8_t)(r > 255.0f ? 255 : r);
				p[3] = (uint8_t)(a > 255.0f ? 255 : a);
			}
		}
	}
}

const lv_image_dsc_t *petskin_frame_sized(int target_w, int target_h, int scale_k,
										  petskin_anim_t anim, int frame_idx, bool flip_x) {
	scale_k = clamp_scale(scale_k);
	ensure_native_loaded();

	int use_anim = (anim >= 0 && anim < PETSKIN_ANIM_COUNT && anim_counts[anim] > 0)
					   ? (int)anim
					   : (int)PETSKIN_ANIM_IDLE;
	int cnt = anim_counts[use_anim];
	if (cnt <= 0) {
		return (scale_k <= 2) ? &pikachu_2x : &pikachu_3x;
	}
	int use_idx = frame_idx % cnt;
	if (use_idx < 0) use_idx += cnt;

	const native_frame_t *nf = &anim_frames[use_anim][use_idx];
	if (nf->w <= 0 || nf->h <= 0 || (!nf->lazy_hd && !nf->bgra)) {
		return (scale_k <= 2) ? &pikachu_2x : &pikachu_3x;
	}

	int out_w = (nf->lazy_hd && target_w > 0) ? target_w : (cur_native_w * scale_k);
	int out_h = (nf->lazy_hd && target_h > 0) ? target_h : (cur_native_h * scale_k);

	if (active_buf && active_buf_w == out_w && active_buf_h == out_h &&
		active_scale == scale_k && active_anim == use_anim &&
		active_frame_idx == use_idx && active_flip_x == flip_x &&
		strcmp(active_loaded_id, active_id) == 0) {
		return &active_dsc;
	}

	if (!alloc_active_buf(out_w, out_h)) {
		return (scale_k <= 2) ? &pikachu_2x : &pikachu_3x;
	}

	if (nf->lazy_hd) {
		int sw = 0, sh = 0;
		uint8_t *rgba = load_png_rgba(nf->src_path, &sw, &sh);
		if (!rgba) {
			return (scale_k <= 2) ? &pikachu_2x : &pikachu_3x;
		}
		int cx = nf->crop_x;
		int cw = nf->crop_w > 0 ? nf->crop_w : sw;
		int ch = nf->crop_h > 0 ? nf->crop_h : sh;
		if (cx + cw > sw) cw = sw - cx;
		if (ch > sh) ch = sh;
		render_hd_resample(active_buf, out_w, out_h, rgba, sw, cx, cw, ch, flip_x);
		stbi_image_free(rgba);
	} else {
		// Crisp integer nearest-neighbor scale with bottom-center alignment if a frame is smaller.
		int dst_w = nf->w * scale_k;
		int dst_h = nf->h * scale_k;
		int off_x = (out_w - dst_w) / 2;
		int off_y = out_h - dst_h;
		if (dst_w != out_w || dst_h != out_h) {
			memset(active_buf, 0, (size_t)out_w * (size_t)out_h * 4);
		}
		for (int sy = 0; sy < nf->h; sy++) {
			for (int sx = 0; sx < nf->w; sx++) {
				int src_x = flip_x ? (nf->w - 1 - sx) : sx;
				const uint8_t *s = nf->bgra + ((size_t)sy * (size_t)nf->w + (size_t)src_x) * 4;
				uint8_t b = s[0], g = s[1], r = s[2], a = s[3];
				int base_x = off_x + sx * scale_k;
				int base_y = off_y + sy * scale_k;
				for (int ky = 0; ky < scale_k; ky++) {
					int dy = base_y + ky;
					if (dy < 0 || dy >= out_h) continue;
					uint8_t *row = active_buf + (size_t)dy * (size_t)out_w * 4;
					for (int kx = 0; kx < scale_k; kx++) {
						int dx = base_x + kx;
						if (dx < 0 || dx >= out_w) continue;
						uint8_t *p = row + (size_t)dx * 4;
						p[0] = b;
						p[1] = g;
						p[2] = r;
						p[3] = a;
					}
				}
			}
		}
	}

	active_scale = scale_k;
	active_anim = use_anim;
	active_frame_idx = use_idx;
	active_flip_x = flip_x;
	snprintf(active_loaded_id, sizeof(active_loaded_id), "%s", active_id);
	return &active_dsc;
}

const lv_image_dsc_t *petskin_frame(int scale_k, petskin_anim_t anim, int frame_idx, bool flip_x) {
	return petskin_frame_sized(0, 0, scale_k, anim, frame_idx, flip_x);
}

const lv_image_dsc_t *petskin_image(int scale_k) {
	return petskin_frame(scale_k, PETSKIN_ANIM_IDLE, 0, false);
}
