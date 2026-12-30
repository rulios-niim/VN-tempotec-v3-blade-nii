#include "gba.h"

#ifndef GBA_CORE
#define GBA_CORE 0
#endif

#include <errno.h>
#include <linux/input.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "src/system/audio/audio.h"
#include "src/system/core/config.h"
#include "src/system/device/sysinfo.h"
#include "src/system/gba/gbadb.h"
#include "src/system/gearboy/savethumb.h"

// Hardware button mapping is always available (used by Settings UI even if
// GBA_CORE is disabled at build time).
static const char *const HW_SLOT_KEYS[GBA_HW_SLOT_COUNT] = {
	"hw_vol_up", "hw_vol_dn", "hw_prev", "hw_play", "hw_next",
};

static const int HW_SLOT_DEFAULTS[GBA_HW_SLOT_COUNT] = {
	GBA_HW_SYSTEM, // Vol+
	GBA_HW_SYSTEM, // Vol-
	GBA_HW_L,      // Prev
	GBA_HW_START,  // Play
	GBA_HW_R,      // Next
};

static int hw_map_cache[GBA_HW_SLOT_COUNT] = {
	GBA_HW_SYSTEM, GBA_HW_SYSTEM, GBA_HW_L, GBA_HW_START, GBA_HW_R,
};
static bool hw_map_loaded;

static void hw_map_ensure_loaded(void) {
	if (__atomic_load_n(&hw_map_loaded, __ATOMIC_ACQUIRE)) {
		return;
	}
	for (int i = 0; i < GBA_HW_SLOT_COUNT; i++) {
		int v = (int)config_get_int("gba", HW_SLOT_KEYS[i], HW_SLOT_DEFAULTS[i]);
		if (v < 0 || v >= GBA_HW_COUNT) {
			v = HW_SLOT_DEFAULTS[i];
		}
		__atomic_store_n(&hw_map_cache[i], v, __ATOMIC_RELEASE);
	}
	__atomic_store_n(&hw_map_loaded, true, __ATOMIC_RELEASE);
}

gba_hw_action_t gba_hw_get(gba_hw_slot_t slot) {
	if (slot < 0 || slot >= GBA_HW_SLOT_COUNT) {
		return GBA_HW_SYSTEM;
	}
	hw_map_ensure_loaded();
	return (gba_hw_action_t)__atomic_load_n(&hw_map_cache[slot], __ATOMIC_ACQUIRE);
}

void gba_hw_set(gba_hw_slot_t slot, gba_hw_action_t action) {
	if (slot < 0 || slot >= GBA_HW_SLOT_COUNT) {
		return;
	}
	if (action < 0 || action >= GBA_HW_COUNT) {
		action = GBA_HW_SYSTEM;
	}
	hw_map_ensure_loaded();
	__atomic_store_n(&hw_map_cache[slot], (int)action, __ATOMIC_RELEASE);
	config_set_int("gba", HW_SLOT_KEYS[slot], (int)action);
	config_save();
}

void gba_hw_apply_preset(int preset_id) {
	static const gba_hw_action_t PRESETS[3][GBA_HW_SLOT_COUNT] = {
		// 0: Standard (keep volume on system, Prev=L, Play=Start, Next=R)
		{GBA_HW_SYSTEM, GBA_HW_SYSTEM, GBA_HW_L, GBA_HW_START, GBA_HW_R},
		// 1: BigScreen (Vol+/Vol- = L/R, Prev=Select, Play=Menu, Next=Start)
		{GBA_HW_L, GBA_HW_R, GBA_HW_SELECT, GBA_HW_MENU, GBA_HW_START},
		// 2: Landscape Action (Vol+=L, Vol-=R, Prev=B, Play=Start, Next=A)
		{GBA_HW_L, GBA_HW_R, GBA_HW_B, GBA_HW_START, GBA_HW_A},
	};
	if (preset_id < 0 || preset_id > 2) {
		return;
	}
	for (int i = 0; i < GBA_HW_SLOT_COUNT; i++) {
		__atomic_store_n(&hw_map_cache[i], (int)PRESETS[preset_id][i], __ATOMIC_RELEASE);
		config_set_int("gba", HW_SLOT_KEYS[i], (int)PRESETS[preset_id][i]);
	}
	__atomic_store_n(&hw_map_loaded, true, __ATOMIC_RELEASE);
	config_save();
}

bool gba_hw_is_mapped_to(gba_hw_action_t action) {
	if (action == GBA_HW_SYSTEM) {
		return false;
	}
	hw_map_ensure_loaded();
	for (int i = 0; i < GBA_HW_SLOT_COUNT; i++) {
		if (__atomic_load_n(&hw_map_cache[i], __ATOMIC_ACQUIRE) == (int)action) {
			return true;
		}
	}
	return false;
}

uint16_t gba_hw_action_bit(gba_hw_action_t action) {
	switch (action) {
	case GBA_HW_L:      return GBA_KEY_L;
	case GBA_HW_R:      return GBA_KEY_R;
	case GBA_HW_A:      return GBA_KEY_A;
	case GBA_HW_B:      return GBA_KEY_B;
	case GBA_HW_START:  return GBA_KEY_START;
	case GBA_HW_SELECT: return GBA_KEY_SELECT;
	case GBA_HW_FF:     return GBA_KEY_FF;
	default:            return 0;
	}
}

static bool input_capture_active;
static void (*hw_menu_cb)(void);
static uint16_t touch_mask;
static uint16_t overlay_mask;
static uint16_t hw_mask;
static bool hw_menu_held;

static bool hw_keys_swapped(void) {
	const sysinfo_model_t *m = sysinfo_model();
	return m && m->media_keys_swapped;
}

static gba_hw_slot_t linux_code_to_slot(int code) {
	switch (code) {
	case KEY_VOLUMEUP:     return GBA_HW_SLOT_VOL_UP;
	case KEY_VOLUMEDOWN:   return GBA_HW_SLOT_VOL_DN;
	case KEY_PLAYPAUSE:    return GBA_HW_SLOT_PLAY;
	case KEY_PREVIOUSSONG: return hw_keys_swapped() ? GBA_HW_SLOT_NEXT : GBA_HW_SLOT_PREV;
	case KEY_NEXTSONG:     return hw_keys_swapped() ? GBA_HW_SLOT_PREV : GBA_HW_SLOT_NEXT;
	default:               return GBA_HW_SLOT_COUNT;
	}
}

void gba_set_input_capture(bool active, void (*on_menu)(void)) {
	__atomic_store_n(&hw_menu_cb, active ? on_menu : NULL, __ATOMIC_RELEASE);
	__atomic_store_n(&input_capture_active, active, __ATOMIC_RELEASE);
	if (!active) {
		gba_clear_hw_keys();
	}
}

void gba_clear_hw_keys(void) {
	__atomic_store_n(&hw_mask, 0, __ATOMIC_RELEASE);
	__atomic_store_n(&hw_menu_held, false, __ATOMIC_RELEASE);
}

bool gba_handle_raw_key(int linux_keycode, bool pressed) {
	if (!__atomic_load_n(&input_capture_active, __ATOMIC_ACQUIRE)) {
		return false;
	}
	gba_hw_slot_t slot = linux_code_to_slot(linux_keycode);
	if (slot == GBA_HW_SLOT_COUNT) {
		return false;
	}
	gba_hw_action_t action = gba_hw_get(slot);
	if (action == GBA_HW_SYSTEM) {
		return false;
	}
	if (action == GBA_HW_MENU) {
		bool was = __atomic_exchange_n(&hw_menu_held, pressed, __ATOMIC_ACQ_REL);
		if (pressed && !was) {
			void (*cb)(void) = __atomic_load_n(&hw_menu_cb, __ATOMIC_ACQUIRE);
			if (cb) {
				cb();
			}
		}
		return true;
	}
	uint16_t bit = gba_hw_action_bit(action);
	if (bit) {
		if (pressed) {
			__atomic_or_fetch(&hw_mask, bit, __ATOMIC_ACQ_REL);
		} else {
			__atomic_and_fetch(&hw_mask, (uint16_t)~bit, __ATOMIC_ACQ_REL);
		}
	}
	return true;
}

#if !GBA_CORE

static int stub_w = 320;
static int stub_h = 213;
static gba_orient_t stub_orient = GBA_ORIENT_PORTRAIT;

void gba_set_viewport(int width, int height, gba_orient_t orient) {
	if (width > 0 && height > 0) {
		stub_w = width;
		stub_h = height;
	}
	stub_orient = orient;
}
int gba_frame_w(void) { return stub_w; }
int gba_frame_h(void) { return stub_h; }
gba_orient_t gba_orient(void) { return stub_orient; }
bool gba_start(const char *rom_path, const char *title) { (void)rom_path; (void)title; return false; }
void gba_stop(void) {}
bool gba_running(void) { return false; }
bool gba_failed(void) { return true; }
const char *gba_title(void) { return ""; }
bool gba_present(void) { return false; }
const uint16_t *gba_screen(void) { return NULL; }
uint32_t gba_frame_count(void) { return 0; }
void gba_set_touch_keys(uint16_t mask) { (void)mask; }
void gba_set_key_overlay(uint16_t mask) { (void)mask; }
void gba_set_paused(bool paused) { (void)paused; }
bool gba_paused(void) { return false; }
void gba_set_muted(bool muted) { (void)muted; }
bool gba_muted(void) { return false; }
void gba_refresh_settings(void) {}
void gba_request_savestate(void) {}
void gba_request_loadstate(void) {}
void gba_request_reset(void) {}
int gba_take_state_result(void) { return 0; }
bool gba_load_state_thumb(uint16_t *dst, int w, int h) { (void)dst; (void)w; (void)h; return false; }

#else

#define AUDIO_BUFFER_MS 46
#define PAUSE_FRAMES    738
#define GBA_FRAME_BUFS  2
#define MAX_VP_W        480
#define MAX_VP_H        480

static pthread_t worker;
static bool thread_live;
static volatile bool stop_flag;
static volatile bool running_flag;
static volatile bool failed_flag;
static volatile bool paused_flag;
static bool muted_flag;
static volatile bool want_savestate;
static volatile bool want_loadstate;
static volatile bool want_reset;
static volatile bool want_settings;
static volatile int state_result;
static bool lcd_grid_flag;
static char gba_state_path[576];

static int vp_w = 320;
static int vp_h = 213;
static gba_orient_t vp_orient = GBA_ORIENT_PORTRAIT;

static pthread_mutex_t screen_lock = PTHREAD_MUTEX_INITIALIZER;
static uint16_t *screen;                 // vp_w * vp_h RGB565
static int screen_alloc_px;
static uint16_t *gba_frames[GBA_FRAME_BUFS]; // 240x160 RGB565
static int16_t *audio_buf;               // GBA_AUDIO_MAX_SAMPLES

static uint16_t x_lut[MAX_VP_H];
static uint16_t y_lut[MAX_VP_H];
static bool lut_dirty = true;

static volatile int write_idx;
static volatile int ready_idx = -1;
static volatile uint32_t frame_count;

static char rom_path[512];
static char title[GBA_TITLE_MAX];

static void rebuild_luts(void) {
	if (vp_orient == GBA_ORIENT_PORTRAIT) {
		for (int x = 0; x < vp_w && x < MAX_VP_H; x++) {
			x_lut[x] = (uint16_t)((x * GBA_WIDTH) / vp_w);
		}
		for (int y = 0; y < vp_h && y < MAX_VP_H; y++) {
			y_lut[y] = (uint16_t)((y * GBA_HEIGHT) / vp_h);
		}
	} else {
		// Rotated 90°/270°: screen height maps along GBA width (240),
		// screen width maps along GBA height (160).
		for (int y = 0; y < vp_h && y < MAX_VP_H; y++) {
			x_lut[y] = (uint16_t)((y * GBA_WIDTH) / vp_h);
		}
		for (int x = 0; x < vp_w && x < MAX_VP_H; x++) {
			y_lut[x] = (uint16_t)((x * GBA_HEIGHT) / vp_w);
		}
	}
	lut_dirty = false;
}

void gba_set_viewport(int width, int height, gba_orient_t orient) {
	if (width < 1) width = 1;
	if (width > MAX_VP_W) width = MAX_VP_W;
	if (height < 1) height = 1;
	if (height > MAX_VP_H) height = MAX_VP_H;

	pthread_mutex_lock(&screen_lock);
	int need_px = width * height;
	if (screen && need_px > screen_alloc_px) {
		uint16_t *grown = calloc(1, (size_t)need_px * sizeof(uint16_t));
		if (grown) {
			free(screen);
			screen = grown;
			screen_alloc_px = need_px;
		}
	}
	vp_w = width;
	vp_h = height;
	vp_orient = orient;
	lut_dirty = true;
	pthread_mutex_unlock(&screen_lock);
}

int gba_frame_w(void) { return vp_w; }
int gba_frame_h(void) { return vp_h; }
gba_orient_t gba_orient(void) { return vp_orient; }

bool gba_running(void) { return running_flag; }
bool gba_failed(void) { return failed_flag; }
const char *gba_title(void) { return title; }
const uint16_t *gba_screen(void) { return screen; }
uint32_t gba_frame_count(void) { return frame_count; }

void gba_set_touch_keys(uint16_t mask) { __atomic_store_n(&touch_mask, mask, __ATOMIC_RELEASE); }
void gba_set_key_overlay(uint16_t mask) { __atomic_store_n(&overlay_mask, mask, __ATOMIC_RELEASE); }

void gba_set_paused(bool paused) {
	if (paused) {
		__atomic_store_n(&touch_mask, 0, __ATOMIC_RELEASE);
		__atomic_store_n(&overlay_mask, 0, __ATOMIC_RELEASE);
		gba_clear_hw_keys();
	}
	paused_flag = paused;
}

bool gba_paused(void) { return paused_flag; }
void gba_set_muted(bool muted) { __atomic_store_n(&muted_flag, muted, __ATOMIC_RELEASE); }
bool gba_muted(void) { return __atomic_load_n(&muted_flag, __ATOMIC_ACQUIRE); }
void gba_refresh_settings(void) { want_settings = true; }
void gba_request_savestate(void) { want_savestate = true; }
void gba_request_loadstate(void) { want_loadstate = true; }
void gba_request_reset(void) { want_reset = true; }

int gba_take_state_result(void) {
	int r = state_result;
	state_result = 0;
	return r;
}

static inline uint16_t gba_dim75(uint16_t p) {
	return (uint16_t)(p - ((p >> 2) & 0x39E7));
}

static void blit_frame(const uint16_t *src, uint16_t *dst) {
	int bw = vp_w;
	int bh = vp_h;
	bool grid = __atomic_load_n(&lcd_grid_flag, __ATOMIC_RELAXED);
	if (lut_dirty) {
		rebuild_luts();
	}

	if (vp_orient == GBA_ORIENT_PORTRAIT) {
		for (int by = 0; by < bh; by++) {
			const uint16_t *srow = src + (size_t)y_lut[by] * GBA_WIDTH;
			uint16_t *drow = dst + (size_t)by * bw;
			bool gy_dim = grid && (by & 1);
			for (int bx = 0; bx < bw; bx++) {
				uint16_t p = srow[x_lut[bx]];
				if (gy_dim || (grid && (bx & 1))) p = gba_dim75(p);
				drow[bx] = p;
			}
		}
	} else if (vp_orient == GBA_ORIENT_LANDSCAPE_90) {
		// 90° CCW: GBA top sits along the right physical edge (bx = bw - 1).
		for (int by = 0; by < bh; by++) {
			int gx = x_lut[by];
			uint16_t *drow = dst + (size_t)by * bw;
			bool gy_dim = grid && (by & 1);
			for (int bx = 0; bx < bw; bx++) {
				int gy = y_lut[bw - 1 - bx];
				uint16_t p = src[(size_t)gy * GBA_WIDTH + gx];
				if (gy_dim || (grid && (bx & 1))) p = gba_dim75(p);
				drow[bx] = p;
			}
		}
	} else {
		// 270° CW: GBA top sits along the left physical edge (bx = 0).
		for (int by = 0; by < bh; by++) {
			int gx = x_lut[bh - 1 - by];
			uint16_t *drow = dst + (size_t)by * bw;
			bool gy_dim = grid && (by & 1);
			for (int bx = 0; bx < bw; bx++) {
				int gy = y_lut[bx];
				uint16_t p = src[(size_t)gy * GBA_WIDTH + gx];
				if (gy_dim || (grid && (bx & 1))) p = gba_dim75(p);
				drow[bx] = p;
			}
		}
	}
}

bool gba_present(void) {
	pthread_mutex_lock(&screen_lock);
	if (!screen || ready_idx < 0 || vp_w * vp_h > screen_alloc_px) {
		pthread_mutex_unlock(&screen_lock);
		return false;
	}
	for (int attempt = 0; attempt < 2; attempt++) {
		uint32_t before = frame_count;
		int idx = ready_idx;
		if (idx < 0 || idx >= GBA_FRAME_BUFS || !gba_frames[idx]) {
			pthread_mutex_unlock(&screen_lock);
			return false;
		}
		__sync_synchronize();
		blit_frame(gba_frames[idx], screen);
		__sync_synchronize();
		if (frame_count - before < GBA_FRAME_BUFS) {
			pthread_mutex_unlock(&screen_lock);
			return true;
		}
	}
	pthread_mutex_unlock(&screen_lock);
	return true;
}

static void publish_frame(void) {
	__sync_synchronize();
	ready_idx = write_idx;
	frame_count++;
	write_idx = (write_idx + 1) % GBA_FRAME_BUFS;
}

static void pace_silently(struct timespec *deadline) {
	const long frame_ns = 16742706L; // ~59.7275 Hz
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	int64_t lag_ns = (int64_t)(now.tv_sec - deadline->tv_sec) * 1000000000LL + (now.tv_nsec - deadline->tv_nsec);
	if (!deadline->tv_sec || lag_ns > 100000000LL) {
		*deadline = now;
	}
	deadline->tv_nsec += frame_ns;
	if (deadline->tv_nsec >= 1000000000L) {
		deadline->tv_sec++;
		deadline->tv_nsec -= 1000000000L;
	}
	for (;;) {
		clock_gettime(CLOCK_MONOTONIC, &now);
		struct timespec left = {deadline->tv_sec - now.tv_sec, deadline->tv_nsec - now.tv_nsec};
		if (left.tv_nsec < 0) {
			left.tv_sec--;
			left.tv_nsec += 1000000000L;
		}
		if (left.tv_sec < 0 || (left.tv_sec == 0 && left.tv_nsec == 0)) {
			break;
		}
		if (nanosleep(&left, NULL) == 0 || errno != EINTR) {
			break;
		}
	}
}

static void ensure_dir_recursive(const char *path) {
	if (!path || !path[0]) {
		return;
	}
	char buf[640];
	snprintf(buf, sizeof(buf), "%s", path);
	size_t len = strlen(buf);
	while (len > 1 && buf[len - 1] == '/') {
		buf[--len] = '\0';
	}
	for (char *p = buf + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			mkdir(buf, 0755);
			*p = '/';
		}
	}
	mkdir(buf, 0755);
}

static void build_save_paths(const char *rom, char *sav_out, size_t sav_sz, char *state_out, size_t state_sz) {
	const char *base = strrchr(rom, '/');
	base = base ? base + 1 : rom;
	char stem[256];
	snprintf(stem, sizeof(stem), "%s", base);
	char *dot = strrchr(stem, '.');
	if (dot) {
		*dot = '\0';
	}

	const char *saves = gbadb_saves_dir();
	if (saves && saves[0]) {
		ensure_dir_recursive(saves);
		if (access(saves, W_OK) == 0) {
			snprintf(sav_out, sav_sz, "%s/%s.gba.sav", saves, stem);
			snprintf(state_out, state_sz, "%s/%s.gba.state1", saves, stem);
			return;
		}
	}

	// Fallback 1: <rom_dir>/Saves on the same microSD card as the ROM.
	char rom_dir[512];
	snprintf(rom_dir, sizeof(rom_dir), "%s", rom);
	char *slash = strrchr(rom_dir, '/');
	if (slash) {
		*slash = '\0';
		char alt_dir[560];
		snprintf(alt_dir, sizeof(alt_dir), "%s/Saves", rom_dir);
		ensure_dir_recursive(alt_dir);
		if (access(alt_dir, W_OK) == 0) {
			snprintf(sav_out, sav_sz, "%s/%s.gba.sav", alt_dir, stem);
			snprintf(state_out, state_sz, "%s/%s.gba.state1", alt_dir, stem);
			return;
		}
		// Fallback 2: directly beside the ROM file on microSD.
		snprintf(sav_out, sav_sz, "%s/%s.gba.sav", rom_dir, stem);
		snprintf(state_out, state_sz, "%s/%s.gba.state1", rom_dir, stem);
		return;
	}

	snprintf(sav_out, sav_sz, "%s.sav", rom);
	snprintf(state_out, state_sz, "%s.state1", rom);
}

static void *emu_worker(void *unused) {
	(void)unused;

	int bios_mode = (int)config_get_int("gba", "bios_mode", GBA_BIOS_AUTO);
	bool cc = config_get_int("gba", "color_correction", 0) != 0;
	int fs = (int)config_get_int("gba", "frameskip", 0);

	if (!gba_core_open(rom_path, gbadb_bios_dir(), bios_mode, cc, fs)) {
		fprintf(stderr, "gba: failed to open %s\n", rom_path);
		failed_flag = true;
		running_flag = false;
		return NULL;
	}

	char sav_path[576];
	char state_path[576];
	char state_sram_path[600];
	build_save_paths(rom_path, sav_path, sizeof(sav_path), state_path, sizeof(state_path));
	snprintf(state_sram_path, sizeof(state_sram_path), "%s.sram", state_path);
	snprintf(gba_state_path, sizeof(gba_state_path), "%s", state_path);
	__atomic_store_n(&lcd_grid_flag, config_get_int("gba", "lcd_grid", 0) != 0, __ATOMIC_RELEASE);
	gba_core_load_ram(sav_path);
	uint32_t last_ram_hash = gba_core_ram_checksum();
	uint32_t autosave_tick = 0;

	fprintf(stderr, "gba: started %s (sav=%s, state=%s)\n", title, sav_path, state_path);

	bool have_audio = false;
	bool attempted_audio = false;
	bool resume_music = false;
	struct timespec deadline = {0};

	while (!stop_flag) {
		bool muted = __atomic_load_n(&muted_flag, __ATOMIC_ACQUIRE);
		if (muted && attempted_audio) {
			if (have_audio) audio_external_end();
			have_audio = false;
			attempted_audio = false;
			deadline.tv_sec = 0;
			if (resume_music) audio_resume();
			resume_music = false;
		} else if (!muted && !attempted_audio) {
			attempted_audio = true;
			if (!audio_external_is_active()) {
				audio_status_t old_status = audio_get_status();
				bool was_playing = old_status == AUDIO_STATUS_PLAYING;
				char old_path[512] = {0};
				double old_position = 0, old_total = 0;
				if (old_status != AUDIO_STATUS_STOPPED) {
					audio_get_current_file(old_path, sizeof(old_path));
					audio_get_progress(&old_position, &old_total);
				}
				if (was_playing) audio_pause();
				bool clean = audio_suspend_freeze(3000);
				if (!clean && old_path[0]) {
					if (was_playing) audio_play_at(old_path, old_position);
					else audio_play_paused(old_path, old_position);
				}
				resume_music = clean && was_playing;
				if (clean && !stop_flag && !__atomic_load_n(&muted_flag, __ATOMIC_ACQUIRE)) {
					have_audio = audio_external_begin_exclusive_latency(GBA_AUDIO_RATE, 2, 16, AUDIO_BUFFER_MS);
				}
				if (!have_audio && resume_music) {
					audio_resume();
					resume_music = false;
				}
			}
			if (!have_audio) {
				fprintf(stderr, "gba: no audio; running silently\n");
			}
		}

		if (want_settings) {
			want_settings = false;
			__atomic_store_n(&lcd_grid_flag, config_get_int("gba", "lcd_grid", 0) != 0, __ATOMIC_RELEASE);
			gba_core_set_options(config_get_int("gba", "color_correction", 0) != 0,
								 (int)config_get_int("gba", "frameskip", 0));
		}

		if (want_reset) {
			want_reset = false;
			gba_core_reset();
		}

		if (want_savestate) {
			want_savestate = false;
			bool ok = gba_core_save_state(state_path);
			if (ok && ready_idx >= 0 && gba_frames[ready_idx]) {
				savethumb_save(state_path, gba_frames[ready_idx], GBA_WIDTH, GBA_HEIGHT, 120, 80);
			}
			gba_core_save_ram(state_sram_path);
			gba_core_save_ram(sav_path);
			last_ram_hash = gba_core_ram_checksum();
			state_result = ok ? 1 : -1;
		}
		if (want_loadstate) {
			want_loadstate = false;
			bool ok = gba_core_load_state(state_path);
			if (ok) {
				if (access(state_sram_path, R_OK) == 0) {
					gba_core_load_ram(state_sram_path);
					gba_core_save_ram(sav_path);
				}
				last_ram_hash = gba_core_ram_checksum();
				int unused_frames = 0;
				gba_core_run_frame(gba_frames[write_idx], audio_buf, &unused_frames, false);
				publish_frame();
			}
			state_result = ok ? 2 : -2;
		}

		if (paused_flag) {
			if (have_audio) {
				memset(audio_buf, 0, (size_t)PAUSE_FRAMES * 2 * sizeof(*audio_buf));
				audio_external_write(audio_buf, PAUSE_FRAMES);
#ifdef HOST_WEB_EMU
				pace_silently(&deadline);
#endif
			} else {
				pace_silently(&deadline);
			}
			continue;
		}

		uint16_t keys = (uint16_t)(__atomic_load_n(&touch_mask, __ATOMIC_ACQUIRE) |
								   __atomic_load_n(&overlay_mask, __ATOMIC_ACQUIRE) |
								   __atomic_load_n(&hw_mask, __ATOMIC_ACQUIRE));
		bool ff = (keys & GBA_KEY_FF) != 0;
		gba_core_set_keys((uint16_t)(keys & ~GBA_KEY_FF));

		int produced_frames = 0;
		gba_core_run_frame(gba_frames[write_idx], audio_buf, &produced_frames, ff);
		publish_frame();

		// Periodically auto-flush modified in-game SRAM/Flash saves to microSD (~2.5s).
		if (++autosave_tick >= 150) {
			autosave_tick = 0;
			uint32_t h = gba_core_ram_checksum();
			if (h != last_ram_hash) {
				if (gba_core_save_ram(sav_path)) {
					last_ram_hash = h;
				}
			}
		}

		if (have_audio && produced_frames > 0) {
			audio_external_write(audio_buf, produced_frames);
#ifdef HOST_WEB_EMU
			pace_silently(&deadline);
#endif
		} else {
			pace_silently(&deadline);
		}
	}

	if (have_audio) {
		audio_external_end();
	}
	if (resume_music) {
		audio_resume();
	}

	gba_core_save_ram(sav_path);
	gba_core_close();
	running_flag = false;
	return NULL;
}

bool gba_start(const char *rom_path_in, const char *title_in) {
	if (!rom_path_in || !rom_path_in[0] || running_flag) {
		return false;
	}
	if (thread_live) {
		pthread_join(worker, NULL);
		thread_live = false;
	}

	pthread_mutex_lock(&screen_lock);
	int need_px = vp_w * vp_h;
	if (!screen || need_px > screen_alloc_px) {
		free(screen);
		screen = calloc(1, (size_t)need_px * sizeof(uint16_t));
		screen_alloc_px = screen ? need_px : 0;
	}
	lut_dirty = true;
	pthread_mutex_unlock(&screen_lock);

	for (int i = 0; i < GBA_FRAME_BUFS; i++) {
		if (!gba_frames[i]) {
			gba_frames[i] = calloc(1, (size_t)GBA_WIDTH * GBA_HEIGHT * sizeof(uint16_t));
		}
	}
	if (!audio_buf) {
		audio_buf = calloc(GBA_AUDIO_MAX_SAMPLES, sizeof(*audio_buf));
	}
	if (!screen || !gba_frames[0] || !gba_frames[1] || !audio_buf) {
		fprintf(stderr, "gba: not enough memory for frame/audio buffers\n");
		failed_flag = true;
		return false;
	}

	snprintf(rom_path, sizeof(rom_path), "%s", rom_path_in);
	snprintf(title, sizeof(title), "%s", title_in && title_in[0] ? title_in : rom_path_in);

	frame_count = 0;
	write_idx = 0;
	ready_idx = -1;
	__atomic_store_n(&touch_mask, 0, __ATOMIC_RELEASE);
	__atomic_store_n(&overlay_mask, 0, __ATOMIC_RELEASE);
	gba_clear_hw_keys();
	paused_flag = false;
	gba_set_muted(config_get_int("gba", "mute", 0) != 0);
	want_savestate = false;
	want_loadstate = false;
	want_reset = false;
	want_settings = false;
	state_result = 0;
	stop_flag = false;
	failed_flag = false;
	running_flag = true;

	if (pthread_create(&worker, NULL, emu_worker, NULL) != 0) {
		fprintf(stderr, "gba: failed to start worker thread\n");
		running_flag = false;
		return false;
	}
	thread_live = true;
	return true;
}

void gba_stop(void) {
	if (!thread_live) {
		return;
	}
	stop_flag = true;
	paused_flag = false;
	pthread_join(worker, NULL);
	thread_live = false;
	running_flag = false;
	__atomic_store_n(&touch_mask, 0, __ATOMIC_RELEASE);
	__atomic_store_n(&overlay_mask, 0, __ATOMIC_RELEASE);
	gba_clear_hw_keys();
	title[0] = '\0';

	pthread_mutex_lock(&screen_lock);
	free(screen);
	screen = NULL;
	screen_alloc_px = 0;
	pthread_mutex_unlock(&screen_lock);

	for (int i = 0; i < GBA_FRAME_BUFS; i++) {
		free(gba_frames[i]);
		gba_frames[i] = NULL;
	}
	free(audio_buf);
	audio_buf = NULL;
}

bool gba_load_state_thumb(uint16_t *dst, int w, int h) {
	if (!dst || !gba_state_path[0]) {
		return false;
	}
	return savethumb_load(gba_state_path, dst, w, h);
}

#endif /* GBA_CORE */
