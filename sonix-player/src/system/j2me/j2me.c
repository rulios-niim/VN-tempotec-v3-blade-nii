#include "j2me.h"

#ifndef J2ME_CORE
#define J2ME_CORE 0
#endif

#ifndef HOST_BUILD
#include "lvgl/lvgl.h"
#endif

#include "src/system/audio/audio.h"
#include "src/system/core/config.h"
#include "src/system/device/power.h"
#include "src/system/device/sysinfo.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <linux/input.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#if J2ME_CORE
#include "nj2me/nj_device.h"
#include "nj2me/nj_gfx.h"
#include "nj2me/nj_port.h"
#endif

static const char *const HW_SLOT_KEYS[J2ME_HW_SLOT_COUNT] = {
	"hw_vol_up", "hw_vol_dn", "hw_prev", "hw_play", "hw_next",
};

static const char *const HW_SLOT_NAMES[J2ME_HW_SLOT_COUNT] = {
	"Vol +", "Vol -", "Prev", "Play", "Next",
};

static const int HW_DEFAULTS[J2ME_HW_SLOT_COUNT] = {
	J2ME_ACT_SYSTEM,   // Vol+
	J2ME_ACT_SYSTEM,   // Vol-
	J2ME_ACT_SOFT_L,   // Prev
	J2ME_ACT_FIRE_OK,  // Play
	J2ME_ACT_SOFT_R,   // Next
};

static const char *const HW_ACTION_CFG[J2ME_ACT_COUNT] = {
	"system", "ok", "soft_l", "soft_r", "up", "down", "left", "right",
	"key_0", "key_star", "key_hash", "menu_exit",
};

static const char *const HW_ACTION_LABELS[J2ME_ACT_COUNT] = {
	"System", "OK / Fire", "Soft Left", "Soft Right",
	"Up", "Down", "Left", "Right",
	"Key 0", "Key *", "Key #", "Menu / Exit",
};

static int clamp_int(int v, int lo, int hi) {
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}

static bool is_j2me_file(const char *name) {
	const char *dot = strrchr(name, '.');
	if (!dot) return false;
	return strcasecmp(dot, ".jar") == 0 || strcasecmp(dot, ".jad") == 0;
}

static void scan_dir(const char *dir_path, j2me_rom_t *out, int max, int *count) {
	if (!dir_path || !dir_path[0] || *count >= max) return;
	DIR *d = opendir(dir_path);
	if (!d) return;

	struct dirent *ent;
	while ((ent = readdir(d)) != NULL && *count < max) {
		if (ent->d_name[0] == '.') continue;
		if (!is_j2me_file(ent->d_name)) continue;

		char full[J2ME_PATH_MAX];
		int n = snprintf(full, sizeof(full), "%s/%s", dir_path, ent->d_name);
		if (n <= 0 || (size_t)n >= sizeof(full)) continue;

		struct stat st;
		if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) continue;

		j2me_rom_t *r = &out[*count];
		const char *dot = strrchr(ent->d_name, '.');
		size_t base_len = dot ? (size_t)(dot - ent->d_name) : strlen(ent->d_name);
		if (base_len >= sizeof(r->name)) base_len = sizeof(r->name) - 1;
		memcpy(r->name, ent->d_name, base_len);
		r->name[base_len] = '\0';
		snprintf(r->path, sizeof(r->path), "%s", full);
		r->size_kb = (uint32_t)((st.st_size + 1023) / 1024);
		(*count)++;
	}
	closedir(d);
}

int j2me_scan(const char *sd_root, j2me_rom_t *out, int max) {
	if (!sd_root || !sd_root[0] || !out || max <= 0) return 0;
	int count = 0;
	char p1[320], p2[320];
	snprintf(p1, sizeof(p1), "%s/Games/J2ME", sd_root);
	snprintf(p2, sizeof(p2), "%s/J2ME", sd_root);
	scan_dir(p1, out, max, &count);
	scan_dir(p2, out, max, &count);
	for (int i = 1; i < count; i++) {
		j2me_rom_t tmp = out[i];
		int j = i - 1;
		while (j >= 0 && strcasecmp(out[j].name, tmp.name) > 0) {
			out[j + 1] = out[j];
			j--;
		}
		out[j + 1] = tmp;
	}
	return count;
}

int j2me_keypad_mode(void) {
	return clamp_int((int)config_get_int("j2me", "keypad_mode", J2ME_KEYPAD_FULL_T9), 0, J2ME_KEYPAD_MODE_COUNT - 1);
}

void j2me_set_keypad_mode(int mode) {
	mode = clamp_int(mode, 0, J2ME_KEYPAD_MODE_COUNT - 1);
	config_set_int("j2me", "keypad_mode", mode);
	if (mode == J2ME_KEYPAD_FULL_T9) config_set_int("j2me", "vpad_mask", J2ME_VPAD_ALL);
	else if (mode == J2ME_KEYPAD_DPAD_SOFT) config_set_int("j2me", "vpad_mask", J2ME_VPAD_DPAD | J2ME_VPAD_SOFT | J2ME_VPAD_OK);
	else if (mode == J2ME_KEYPAD_MINIMAL) config_set_int("j2me", "vpad_mask", J2ME_VPAD_DPAD | J2ME_VPAD_OK);
	else config_set_int("j2me", "vpad_mask", 0);
	config_save();
}

int j2me_vpad_mask(void) {
	return (int)config_get_int("j2me", "vpad_mask", J2ME_VPAD_ALL) & J2ME_VPAD_ALL;
}

void j2me_set_vpad_mask(int mask) {
	config_set_int("j2me", "vpad_mask", mask & J2ME_VPAD_ALL);
	config_save();
}

int j2me_vpad_opacity_idx(void) {
	return clamp_int((int)config_get_int("j2me", "vpad_opacity", 1), 0, 3);
}

void j2me_set_vpad_opacity_idx(int idx) {
	config_set_int("j2me", "vpad_opacity", clamp_int(idx, 0, 3));
	config_save();
}

int j2me_screen_mode(void) {
	return clamp_int((int)config_get_int("j2me", "screen_mode", 0), 0, 3);
}

void j2me_set_screen_mode(int mode) {
	config_set_int("j2me", "screen_mode", clamp_int(mode, 0, 3));
	config_save();
}

j2me_hw_action_t j2me_hw_get(j2me_hw_slot_t slot) {
	if (slot < 0 || slot >= J2ME_HW_SLOT_COUNT) return J2ME_ACT_SYSTEM;
	int val = (int)config_get_int("j2me", HW_SLOT_KEYS[slot], HW_DEFAULTS[slot]);
	return (j2me_hw_action_t)clamp_int(val, 0, J2ME_ACT_COUNT - 1);
}

void j2me_hw_set(j2me_hw_slot_t slot, j2me_hw_action_t action) {
	if (slot < 0 || slot >= J2ME_HW_SLOT_COUNT) return;
	config_set_int("j2me", HW_SLOT_KEYS[slot], clamp_int((int)action, 0, J2ME_ACT_COUNT - 1));
	config_save();
}

const char *j2me_hw_slot_name(j2me_hw_slot_t slot) {
	return (slot >= 0 && slot < J2ME_HW_SLOT_COUNT) ? HW_SLOT_NAMES[slot] : "?";
}

const char *j2me_hw_action_name(j2me_hw_action_t action) {
	return (action >= 0 && action < J2ME_ACT_COUNT) ? HW_ACTION_LABELS[action] : "?";
}

static bool input_capture_active;
static void (*hw_menu_cb)(void);
static bool hw_menu_held;

static bool hw_keys_swapped(void) {
	const sysinfo_model_t *m = sysinfo_model();
	return m && m->media_keys_swapped;
}

static j2me_hw_slot_t linux_code_to_slot(int code) {
	switch (code) {
	case KEY_VOLUMEUP:     return J2ME_HW_VOL_UP;
	case KEY_VOLUMEDOWN:   return J2ME_HW_VOL_DN;
	case KEY_PLAYPAUSE:    return J2ME_HW_PLAY;
	case KEY_PREVIOUSSONG: return hw_keys_swapped() ? J2ME_HW_NEXT : J2ME_HW_PREV;
	case KEY_NEXTSONG:     return hw_keys_swapped() ? J2ME_HW_PREV : J2ME_HW_NEXT;
	default:               return J2ME_HW_SLOT_COUNT;
	}
}

static int hw_action_to_j2me_key(j2me_hw_action_t act) {
	switch (act) {
	case J2ME_ACT_FIRE_OK:  return J2ME_KEY_FIRE;
	case J2ME_ACT_SOFT_L:   return J2ME_KEY_SOFT_LEFT;
	case J2ME_ACT_SOFT_R:   return J2ME_KEY_SOFT_RIGHT;
	case J2ME_ACT_UP:       return J2ME_KEY_UP;
	case J2ME_ACT_DOWN:     return J2ME_KEY_DOWN;
	case J2ME_ACT_LEFT:     return J2ME_KEY_LEFT;
	case J2ME_ACT_RIGHT:    return J2ME_KEY_RIGHT;
	case J2ME_ACT_KEY_0:    return J2ME_KEY_0;
	case J2ME_ACT_KEY_STAR: return J2ME_KEY_STAR;
	case J2ME_ACT_KEY_HASH: return J2ME_KEY_POUND;
	default:                return J2ME_KEY_NONE;
	}
}

void j2me_set_input_capture(bool active, void (*on_menu)(void)) {
	__atomic_store_n(&hw_menu_cb, active ? on_menu : NULL, __ATOMIC_RELEASE);
	__atomic_store_n(&input_capture_active, active, __ATOMIC_RELEASE);
	if (!active) {
		j2me_clear_hw_keys();
	}
}

void j2me_clear_hw_keys(void) {
	__atomic_store_n(&hw_menu_held, false, __ATOMIC_RELEASE);
}

bool j2me_handle_raw_key(int linux_keycode, bool pressed) {
	if (!__atomic_load_n(&input_capture_active, __ATOMIC_ACQUIRE)) {
		return false;
	}
	j2me_hw_slot_t slot = linux_code_to_slot(linux_keycode);
	if (slot == J2ME_HW_SLOT_COUNT) {
		return false;
	}
	j2me_hw_action_t action = j2me_hw_get(slot);
	if (action == J2ME_ACT_SYSTEM) {
		return false;
	}
	if (action == J2ME_ACT_MENU_EXIT) {
		bool was = __atomic_exchange_n(&hw_menu_held, pressed, __ATOMIC_ACQ_REL);
		if (pressed && !was) {
			void (*cb)(void) = __atomic_load_n(&hw_menu_cb, __ATOMIC_ACQUIRE);
			if (cb) cb();
		}
		return true;
	}
	int k = hw_action_to_j2me_key(action);
	if (k != J2ME_KEY_NONE) {
		j2me_post_key(k, pressed);
	}
	return true;
}

bool j2me_runtime_available(const char *sd_root, char *out_bin, size_t out_sz) {
#if J2ME_CORE
	(void)sd_root;
	if (out_bin && out_sz > 0) snprintf(out_bin, out_sz, "builtin:nano_j2me");
	return true;
#else
	char sd_bin[384] = "";
	if (sd_root && sd_root[0]) {
		snprintf(sd_bin, sizeof(sd_bin), "%s/Games/J2ME/phoneme_kvm", sd_root);
	}
	const char *candidates[] = {
		"/usr/bin/phoneme_kvm",
		"/usr/resource/sonix/bin/phoneme_kvm",
		sd_bin[0] ? sd_bin : NULL,
		NULL,
	};
	for (int i = 0; candidates[i]; i++) {
		if (access(candidates[i], X_OK) == 0) {
			if (out_bin && out_sz > 0) snprintf(out_bin, out_sz, "%s", candidates[i]);
			return true;
		}
	}
	return false;
#endif
}

bool j2me_write_launch_cfg(const char *sd_root, const char *jar_path) {
	if (!sd_root || !sd_root[0] || !jar_path || !jar_path[0]) return false;
	char games_dir[300], j2me_dir[320], cfg_path[360];
	snprintf(games_dir, sizeof(games_dir), "%s/Games", sd_root);
	mkdir(games_dir, 0755);
	snprintf(j2me_dir, sizeof(j2me_dir), "%s/J2ME", games_dir);
	mkdir(j2me_dir, 0755);
	snprintf(cfg_path, sizeof(cfg_path), "%s/.j2me_launch.cfg", j2me_dir);

	FILE *f = fopen(cfg_path, "wb");
	if (!f) return false;
	static const int OPAS[4] = {100, 70, 45, 25};
	fprintf(f,
			"[launch]\n"
			"jar=%s\n"
			"keypad_mode=%d\n"
			"vpad_mask=%d\n"
			"vpad_opacity=%d\n"
			"screen_mode=%d\n\n"
			"[hw_map]\n",
			jar_path,
			j2me_keypad_mode(),
			j2me_vpad_mask(),
			OPAS[j2me_vpad_opacity_idx()],
			j2me_screen_mode());
	for (int i = 0; i < J2ME_HW_SLOT_COUNT; i++) {
		j2me_hw_action_t act = j2me_hw_get((j2me_hw_slot_t)i);
		fprintf(f, "%s=%s\n", HW_SLOT_KEYS[i], HW_ACTION_CFG[act]);
	}
	bool ok = (fflush(f) == 0 && fsync(fileno(f)) == 0);
	return (fclose(f) == 0) && ok;
}

int j2me_launch(const char *sd_root, const char *jar_path) {
	j2me_write_launch_cfg(sd_root, jar_path);
#if J2ME_CORE
	return 0;
#else
	char bin_path[384];
	if (!j2me_runtime_available(sd_root, bin_path, sizeof(bin_path))) {
		return -1;
	}
#ifdef HOST_BUILD
	(void)bin_path;
	return -1;
#else
	char cfg_path[360];
	snprintf(cfg_path, sizeof(cfg_path), "%s/Games/J2ME/.j2me_launch.cfg", sd_root);

	audio_pause();
	bool took_fb = display_video_enter();
	panel_touch_enable(false);

	pid_t pid = fork();
	if (pid == 0) {
		char *argv[] = {bin_path, "-cfg", cfg_path, "-jar", (char *)jar_path, NULL};
		execv(bin_path, argv);
		_exit(127);
	}
	int status = 0;
	if (pid > 0) {
		(void)waitpid(pid, &status, 0);
	}
	panel_touch_enable(true);
	if (took_fb) display_video_exit();
	lv_obj_invalidate(lv_screen_active());
	return (pid > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : 1;
#endif
#endif
}

/* ==========================================================================
 * Built-in nano_j2me runtime bridge
 * ========================================================================== */

#if !J2ME_CORE

bool j2me_start(const char *sd_root, const char *rom_path, const char *title) {
	(void)sd_root; (void)rom_path; (void)title;
	return false;
}
void j2me_stop(void) {}
bool j2me_running(void) { return false; }
bool j2me_failed(void) { return true; }
const char *j2me_title(void) { return ""; }
int j2me_fb_w(void) { return 240; }
int j2me_fb_h(void) { return 320; }
bool j2me_present(void) { return false; }
const uint16_t *j2me_screen(void) { return NULL; }
uint32_t j2me_frame_count(void) { return 0; }
void j2me_post_key(int key_code, bool pressed) { (void)key_code; (void)pressed; }
void j2me_post_pointer(int ev_type, int x, int y) { (void)ev_type; (void)x; (void)y; }
void j2me_set_paused(bool paused) { (void)paused; }
bool j2me_paused(void) { return false; }

#else

#define J2ME_EV_QUEUE_CAP 64
#define J2ME_AUDIO_BUF_MS 60

static pthread_t vm_thread;
static bool vm_thread_live;
static volatile bool vm_running;
static volatile bool vm_failed;
static volatile bool vm_stop_flag;
static volatile bool vm_paused_flag;
static volatile bool vm_quit_sent;

static char cur_sd_root[256];
static char cur_jar_path[J2ME_PATH_MAX];
static char cur_rms_dir[512];
static char cur_title[J2ME_NAME_MAX];
static char cur_font_path[384];

static int fb_w = 240;
static int fb_h = 320;
static uint16_t *vm_fb;         // written by nano_j2me inside display_present
static uint16_t *ready_fb;      // double-buffered snapshot under fb_lock
static uint16_t *ui_fb;         // UI-thread-owned copy read by j2meplay.c
static volatile uint32_t fb_seq;
static uint32_t ui_seen_seq;
static pthread_mutex_t fb_lock = PTHREAD_MUTEX_INITIALIZER;

static nj_event ev_queue[J2ME_EV_QUEUE_CAP];
static int ev_head;
static int ev_tail;
static pthread_mutex_t ev_lock = PTHREAD_MUTEX_INITIALIZER;

static bool pcm_open_flag;
static bool paused_music_flag;

static void mkdir_p(const char *path) {
	if (!path || !path[0]) return;
	char tmp[512];
	snprintf(tmp, sizeof(tmp), "%s", path);
	size_t len = strlen(tmp);
	if (len == 0) return;
	if (tmp[len - 1] == '/') tmp[len - 1] = '\0';
	for (char *p = tmp + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			mkdir(tmp, 0755);
			*p = '/';
		}
	}
	mkdir(tmp, 0755);
}

static uint8_t j2me_key_to_nj(int k) {
	switch (k) {
	case J2ME_KEY_0:          return NJ_KEY_0;
	case J2ME_KEY_1:          return NJ_KEY_1;
	case J2ME_KEY_2:          return NJ_KEY_2;
	case J2ME_KEY_3:          return NJ_KEY_3;
	case J2ME_KEY_4:          return NJ_KEY_4;
	case J2ME_KEY_5:          return NJ_KEY_5;
	case J2ME_KEY_6:          return NJ_KEY_6;
	case J2ME_KEY_7:          return NJ_KEY_7;
	case J2ME_KEY_8:          return NJ_KEY_8;
	case J2ME_KEY_9:          return NJ_KEY_9;
	case J2ME_KEY_STAR:       return NJ_KEY_STAR;
	case J2ME_KEY_POUND:      return NJ_KEY_POUND;
	case J2ME_KEY_UP:         return NJ_KEY_UP;
	case J2ME_KEY_DOWN:       return NJ_KEY_DOWN;
	case J2ME_KEY_LEFT:       return NJ_KEY_LEFT;
	case J2ME_KEY_RIGHT:      return NJ_KEY_RIGHT;
	case J2ME_KEY_FIRE:       return NJ_KEY_FIRE;
	case J2ME_KEY_SOFT_LEFT:  return NJ_KEY_SOFT_LEFT;
	case J2ME_KEY_SOFT_RIGHT: return NJ_KEY_SOFT_RIGHT;
	case J2ME_KEY_CLEAR:      return NJ_KEY_CLEAR;
	default:                  return NJ_KEY_NONE;
	}
}

static void ev_push(const nj_event *ev) {
	pthread_mutex_lock(&ev_lock);
	int next = (ev_tail + 1) % J2ME_EV_QUEUE_CAP;
	if (next != ev_head) {
		ev_queue[ev_tail] = *ev;
		ev_tail = next;
	}
	pthread_mutex_unlock(&ev_lock);
}

void j2me_post_key(int key_code, bool pressed) {
	if (!vm_running) return;
	uint8_t njk = j2me_key_to_nj(key_code);
	if (njk == NJ_KEY_NONE) return;
	nj_event ev;
	memset(&ev, 0, sizeof(ev));
	ev.type = pressed ? NJ_EV_KEY_DOWN : NJ_EV_KEY_UP;
	ev.key = njk;
	ev_push(&ev);
}

void j2me_post_pointer(int ev_type, int x, int y) {
	if (!vm_running) return;
	nj_event ev;
	memset(&ev, 0, sizeof(ev));
	if (ev_type == 0) ev.type = NJ_EV_POINTER_DOWN;
	else if (ev_type == 1) ev.type = NJ_EV_POINTER_UP;
	else ev.type = NJ_EV_POINTER_MOVE;
	ev.id = 0;
	ev.x = (nj_s2)clamp_int(x, 0, fb_w - 1);
	ev.y = (nj_s2)clamp_int(y, 0, fb_h - 1);
	ev_push(&ev);
}

/* ---- nj_port callbacks ---- */

static void *port_alloc(void *ud, nj_size n) {
	(void)ud;
	if (n == 0) n = 16;
	void *p = NULL;
	if (posix_memalign(&p, 16, (size_t)n) != 0) {
		return NULL;
	}
	return p;
}

static void port_free(void *ud, void *p) {
	(void)ud;
	free(p);
}

static nj_u4 port_millis(void *ud) {
	(void)ud;
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (nj_u4)((uint64_t)ts.tv_sec * 1000u + (uint64_t)(ts.tv_nsec / 1000000u));
}

static void sleep_slice_ms(nj_u4 ms) {
	struct timespec ts;
	ts.tv_sec = (time_t)(ms / 1000u);
	ts.tv_nsec = (long)((ms % 1000u) * 1000000u);
	nanosleep(&ts, NULL);
}

static void port_sleep_ms(void *ud, nj_u4 ms) {
	(void)ud;
	while (vm_paused_flag && !vm_stop_flag) {
		sleep_slice_ms(16);
	}
	if (ms > 0 && !vm_stop_flag) {
		sleep_slice_ms(ms > 50 ? 50 : ms);
	}
}

static void port_idle(void *ud) {
	(void)ud;
	while (vm_paused_flag && !vm_stop_flag) {
		sleep_slice_ms(16);
	}
	if (!vm_stop_flag) {
		sleep_slice_ms(1);
	}
}

static void port_log(void *ud, int level, const char *msg) {
	(void)ud;
	if (level <= 1 && msg) {
		fprintf(stderr, "j2me[%d]: %s\n", level, msg);
	}
}

static int port_now(void *ud, nj_datetime *out) {
	(void)ud;
	if (!out) return 0;
	time_t t = time(NULL);
	struct tm lt;
	if (!localtime_r(&t, &lt)) return 0;
	memset(out, 0, sizeof(*out));
	out->year = lt.tm_year + 1900;
	out->month = lt.tm_mon;
	out->day = lt.tm_mday;
	out->hour = lt.tm_hour;
	out->minute = lt.tm_min;
	out->second = lt.tm_sec;
	out->weekday = lt.tm_wday;
	out->tz_offset = (nj_s4)(lt.tm_gmtoff / 60);
	return 1;
}

static int port_display_init(void *ud, int *w, int *h, int *stride, void **pixels) {
	(void)ud;
	*w = fb_w;
	*h = fb_h;
	*stride = fb_w * 2;
	*pixels = vm_fb;
	return NJ_PIXFMT_RGB565;
}

static void port_display_present(void *ud, int x, int y, int w, int h) {
	(void)ud; (void)x; (void)y; (void)w; (void)h;
	if (!vm_fb || !ready_fb) return;
	size_t bytes = (size_t)fb_w * (size_t)fb_h * 2u;
	pthread_mutex_lock(&fb_lock);
	memcpy(ready_fb, vm_fb, bytes);
	__atomic_add_fetch(&fb_seq, 1u, __ATOMIC_RELEASE);
	pthread_mutex_unlock(&fb_lock);
}

static int port_input_poll(void *ud, nj_event *ev) {
	(void)ud;
	if (!ev) return 0;
	if (vm_stop_flag && !vm_quit_sent) {
		vm_quit_sent = true;
		memset(ev, 0, sizeof(*ev));
		ev->type = NJ_EV_QUIT;
		return 1;
	}
	pthread_mutex_lock(&ev_lock);
	if (ev_head == ev_tail) {
		pthread_mutex_unlock(&ev_lock);
		return 0;
	}
	*ev = ev_queue[ev_head];
	ev_head = (ev_head + 1) % J2ME_EV_QUEUE_CAP;
	pthread_mutex_unlock(&ev_lock);
	return 1;
}

static void resolve_rms_path(const char *name, char *out, size_t out_sz) {
	if (!name || !name[0]) {
		out[0] = '\0';
		return;
	}
	if (name[0] == '/') {
		snprintf(out, out_sz, "%s", name);
		return;
	}
	if (cur_rms_dir[0]) {
		mkdir_p(cur_rms_dir);
		snprintf(out, out_sz, "%s/%s", cur_rms_dir, name);
	} else {
		snprintf(out, out_sz, "%s", name);
	}
}

static int port_file_open(void *ud, const char *name, const char *mode, nj_file *out) {
	(void)ud;
	if (!name || !mode || !out) return NJ_ERR;
	char full[640];
	resolve_rms_path(name, full, sizeof(full));
	if (!full[0]) return NJ_ERR;
	if (strchr(mode, 'w') || strchr(mode, 'a') || strchr(mode, '+')) {
		char parent[640];
		snprintf(parent, sizeof(parent), "%s", full);
		char *slash = strrchr(parent, '/');
		if (slash && slash != parent) {
			*slash = '\0';
			mkdir_p(parent);
		}
	}

	FILE *f = fopen(full, mode);
	if (!f) return NJ_ERR;

	long sz = 0;
	if (fseek(f, 0, SEEK_END) == 0) {
		sz = ftell(f);
		if (sz < 0) sz = 0;
		fseek(f, 0, SEEK_SET);
	}
	memset(out, 0, sizeof(*out));
	out->handle = f;
	out->size = (nj_u4)sz;
	out->pos = 0;
	return NJ_OK;
}

static nj_s4 port_file_read(void *ud, nj_file *f, void *buf, nj_u4 n) {
	(void)ud;
	if (!f || !f->handle || !buf) return -1;
	size_t got = fread(buf, 1, (size_t)n, (FILE *)f->handle);
	f->pos += (nj_u4)got;
	return (nj_s4)got;
}

static nj_s4 port_file_write(void *ud, nj_file *f, const void *buf, nj_u4 n) {
	(void)ud;
	if (!f || !f->handle || !buf) return -1;
	size_t put = fwrite(buf, 1, (size_t)n, (FILE *)f->handle);
	f->pos += (nj_u4)put;
	if (f->pos > f->size) f->size = f->pos;
	return (nj_s4)put;
}

static int port_file_seek(void *ud, nj_file *f, nj_u4 pos) {
	(void)ud;
	if (!f || !f->handle) return NJ_ERR;
	if (fseek((FILE *)f->handle, (long)pos, SEEK_SET) != 0) return NJ_ERR;
	f->pos = pos;
	return NJ_OK;
}

static void port_file_close(void *ud, nj_file *f) {
	(void)ud;
	if (!f || !f->handle) return;
	FILE *fp = (FILE *)f->handle;
	fflush(fp);
	fsync(fileno(fp));
	fclose(fp);
	f->handle = NULL;
}

static int port_file_remove(void *ud, const char *name) {
	(void)ud;
	char full[640];
	resolve_rms_path(name, full, sizeof(full));
	return (full[0] && remove(full) == 0) ? NJ_OK : NJ_ERR;
}

static int port_file_exists(void *ud, const char *name) {
	(void)ud;
	char full[640];
	resolve_rms_path(name, full, sizeof(full));
	return (full[0] && access(full, F_OK) == 0) ? 1 : 0;
}

static int port_pcm_open(void *ud, int sample_rate, int channels) {
	(void)ud;
	if (pcm_open_flag) {
		audio_external_end();
		pcm_open_flag = false;
	}
	if (audio_external_is_active()) {
		return -1;
	}
	if (audio_get_status() == AUDIO_STATUS_PLAYING) {
		audio_pause();
		paused_music_flag = true;
	}
	if (!audio_external_begin_exclusive_latency(sample_rate, channels, 16, J2ME_AUDIO_BUF_MS)) {
		return -1;
	}
	pcm_open_flag = true;
	return 0;
}

static int port_pcm_write(void *ud, const nj_s2 *samples, int frames) {
	(void)ud;
	if (!pcm_open_flag || !samples || frames <= 0) return 0;
	int w = audio_external_write(samples, frames);
	return w > 0 ? w : 0;
}

static void port_pcm_close(void *ud) {
	(void)ud;
	if (pcm_open_flag) {
		audio_external_end();
		pcm_open_flag = false;
	}
}

static bool resolve_jad_to_jar(const char *path, char *out_jar, size_t out_sz) {
	const char *dot = strrchr(path, '.');
	if (!dot || strcasecmp(dot, ".jad") != 0) {
		snprintf(out_jar, out_sz, "%s", path);
		return access(out_jar, R_OK) == 0;
	}

	char dir[J2ME_PATH_MAX];
	const char *slash = strrchr(path, '/');
	if (slash) {
		size_t dl = (size_t)(slash - path);
		if (dl >= sizeof(dir)) dl = sizeof(dir) - 1;
		memcpy(dir, path, dl);
		dir[dl] = '\0';
	} else {
		dir[0] = '\0';
	}

	FILE *f = fopen(path, "r");
	if (f) {
		char line[512];
		while (fgets(line, sizeof(line), f)) {
			if (strncasecmp(line, "MIDlet-Jar-URL:", 15) == 0) {
				char *val = line + 15;
				while (*val == ' ' || *val == '\t') val++;
				char *end = val + strlen(val);
				while (end > val && (end[-1] == '\r' || end[-1] == '\n' || end[-1] == ' ' || end[-1] == '\t')) {
					*--end = '\0';
				}
				if (val[0] && strncasecmp(val, "http://", 7) != 0 && strncasecmp(val, "https://", 8) != 0) {
					if (val[0] == '/') snprintf(out_jar, out_sz, "%s", val);
					else if (dir[0]) snprintf(out_jar, out_sz, "%s/%s", dir, val);
					else snprintf(out_jar, out_sz, "%s", val);
					if (access(out_jar, R_OK) == 0) {
						fclose(f);
						return true;
					}
				}
				break;
			}
		}
		fclose(f);
	}

	// Fallback: same stem with .jar extension.
	size_t stem_len = (size_t)(dot - path);
	if (stem_len + 5 < out_sz) {
		memcpy(out_jar, path, stem_len);
		memcpy(out_jar + stem_len, ".jar", 5);
		if (access(out_jar, R_OK) == 0) return true;
	}
	return false;
}

static void pick_font_path(const char *sd_root, char *out, size_t out_sz) {
	char sd_noto[320] = "";
	char sd_nunito[320] = "";
	if (sd_root && sd_root[0]) {
		snprintf(sd_noto, sizeof(sd_noto), "%s/Fonts/NotoSans-Regular.ttf", sd_root);
		snprintf(sd_nunito, sizeof(sd_nunito), "%s/Fonts/Nunito-Regular.ttf", sd_root);
	}
	const char *cands[] = {
		"/usr/resource/sonix/fonts/NotoSans-Regular.ttf",
		"assets/fonts/NotoSans-Regular.ttf",
		"../sonix-packer/assets/V3_Blaze/usr/resource/sonix/fonts/NotoSans-Regular.ttf",
		sd_noto[0] ? sd_noto : NULL,
		sd_nunito[0] ? sd_nunito : NULL,
		NULL,
	};
	for (int i = 0; cands[i]; i++) {
		if (access(cands[i], R_OK) == 0) {
			snprintf(out, out_sz, "%s", cands[i]);
			return;
		}
	}
	out[0] = '\0';
}

static void *vm_worker(void *unused) {
	(void)unused;

	nj_port port;
	memset(&port, 0, sizeof(port));
	port.name = "sonix-v3-j2me";
	port.alloc = port_alloc;
	port.free = port_free;
	port.millis = port_millis;
	port.sleep_ms = port_sleep_ms;
	port.idle = port_idle;
	port.log = port_log;
	port.now = port_now;
	port.display_init = port_display_init;
	port.display_present = port_display_present;
	port.input_poll = port_input_poll;
	port.file_open = port_file_open;
	port.file_read = port_file_read;
	port.file_write = port_file_write;
	port.file_seek = port_file_seek;
	port.file_close = port_file_close;
	port.file_remove = port_file_remove;
	port.file_exists = port_file_exists;
	port.pcm_open = port_pcm_open;
	port.pcm_write = port_pcm_write;
	port.pcm_close = port_pcm_close;
	port.width = fb_w;
	port.height = fb_h;

	nj_run_opts opts;
	memset(&opts, 0, sizeof(opts));
	opts.jar_path = cur_jar_path;
	opts.heap_bytes = 8u * 1024u * 1024u;
	opts.device = nj_device_find("nokia6230");
	if (cur_font_path[0]) {
		opts.font_path = cur_font_path;
	}

	int rc = nj_run(&port, &opts);
	if (rc < 0 && !vm_stop_flag) {
		fprintf(stderr, "j2me: nj_run failed (%d) for %s\n", rc, cur_jar_path);
		vm_failed = true;
	}

	port_pcm_close(NULL);
	if (paused_music_flag) {
		paused_music_flag = false;
		audio_resume();
	}

	vm_running = false;
	return NULL;
}

bool j2me_start(const char *sd_root, const char *rom_path, const char *title) {
	j2me_stop();
	if (!rom_path || !rom_path[0]) return false;

	if (!resolve_jad_to_jar(rom_path, cur_jar_path, sizeof(cur_jar_path))) {
		fprintf(stderr, "j2me: cannot find .jar for %s\n", rom_path);
		vm_failed = true;
		return false;
	}
	snprintf(cur_sd_root, sizeof(cur_sd_root), "%s", sd_root ? sd_root : "");
	snprintf(cur_title, sizeof(cur_title), "%s", (title && title[0]) ? title : "J2ME");

	// Per-game RMS save directory: <sd_root>/Games/J2ME/Saves/<stem>
	const char *base = strrchr(cur_jar_path, '/');
	base = base ? base + 1 : cur_jar_path;
	char stem[128];
	snprintf(stem, sizeof(stem), "%s", base);
	char *dot = strrchr(stem, '.');
	if (dot) *dot = '\0';
	if (cur_sd_root[0]) {
		snprintf(cur_rms_dir, sizeof(cur_rms_dir), "%s/Games/J2ME/Saves/%s", cur_sd_root, stem);
		mkdir_p(cur_rms_dir);
	} else {
		// Derive ROM parent dir on microSD so RMS saves never fall back to CWD.
		char rom_dir[440];
		snprintf(rom_dir, sizeof(rom_dir), "%s", cur_jar_path);
		char *slash = strrchr(rom_dir, '/');
		if (slash && slash != rom_dir) {
			*slash = '\0';
			snprintf(cur_rms_dir, sizeof(cur_rms_dir), "%s/Saves/%s", rom_dir, stem);
			mkdir_p(cur_rms_dir);
		} else {
			cur_rms_dir[0] = '\0';
		}
	}

	pick_font_path(cur_sd_root, cur_font_path, sizeof(cur_font_path));
	j2me_write_launch_cfg(cur_sd_root, cur_jar_path);

	int sm = j2me_screen_mode();
	if (sm == 2) {
		fb_w = 176; fb_h = 220;
	} else if (sm == 3) {
		fb_w = 320; fb_h = 240;
	} else {
		fb_w = 240; fb_h = 320;
	}

	size_t bytes = (size_t)fb_w * (size_t)fb_h * 2u;
	vm_fb = calloc(1, bytes);
	ready_fb = calloc(1, bytes);
	ui_fb = calloc(1, bytes);
	if (!vm_fb || !ready_fb || !ui_fb) {
		free(vm_fb); vm_fb = NULL;
		free(ready_fb); ready_fb = NULL;
		free(ui_fb); ui_fb = NULL;
		vm_failed = true;
		return false;
	}

	pthread_mutex_lock(&ev_lock);
	ev_head = ev_tail = 0;
	pthread_mutex_unlock(&ev_lock);

	fb_seq = 0;
	ui_seen_seq = 0;
	vm_stop_flag = false;
	vm_paused_flag = false;
	vm_quit_sent = false;
	vm_failed = false;
	pcm_open_flag = false;
	paused_music_flag = false;
	vm_running = true;

	if (pthread_create(&vm_thread, NULL, vm_worker, NULL) != 0) {
		fprintf(stderr, "j2me: failed to create VM thread\n");
		vm_running = false;
		vm_failed = true;
		free(vm_fb); vm_fb = NULL;
		free(ready_fb); ready_fb = NULL;
		free(ui_fb); ui_fb = NULL;
		return false;
	}
	vm_thread_live = true;
	return true;
}

void j2me_stop(void) {
	if (!vm_thread_live) {
		return;
	}
	vm_stop_flag = true;
	vm_paused_flag = false;
	pthread_join(vm_thread, NULL);
	vm_thread_live = false;
	vm_running = false;
	j2me_clear_hw_keys();

	pthread_mutex_lock(&fb_lock);
	free(vm_fb); vm_fb = NULL;
	free(ready_fb); ready_fb = NULL;
	free(ui_fb); ui_fb = NULL;
	pthread_mutex_unlock(&fb_lock);
}

bool j2me_running(void) { return vm_running; }
bool j2me_failed(void) { return vm_failed; }
const char *j2me_title(void) { return cur_title; }
int j2me_fb_w(void) { return fb_w; }
int j2me_fb_h(void) { return fb_h; }
const uint16_t *j2me_screen(void) { return ui_fb; }
uint32_t j2me_frame_count(void) { return __atomic_load_n(&fb_seq, __ATOMIC_ACQUIRE); }

bool j2me_present(void) {
	uint32_t seq = __atomic_load_n(&fb_seq, __ATOMIC_ACQUIRE);
	if (!ui_fb || !ready_fb || seq == ui_seen_seq) {
		return false;
	}
	size_t bytes = (size_t)fb_w * (size_t)fb_h * 2u;
	pthread_mutex_lock(&fb_lock);
	if (ready_fb && ui_fb) {
		memcpy(ui_fb, ready_fb, bytes);
		ui_seen_seq = fb_seq;
	}
	pthread_mutex_unlock(&fb_lock);
	return true;
}

void j2me_set_paused(bool paused) { vm_paused_flag = paused; }
bool j2me_paused(void) { return vm_paused_flag; }

#endif /* J2ME_CORE */
