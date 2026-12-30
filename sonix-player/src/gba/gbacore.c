#include "gbacore.h"

#ifndef GBA_CORE
#define GBA_CORE 0
#endif

#if !GBA_CORE

#include <stddef.h>

bool gba_core_open(const char *rom_path, const char *bios_dir, int bios_mode, bool color_correction, int frameskip) {
	(void)rom_path;
	(void)bios_dir;
	(void)bios_mode;
	(void)color_correction;
	(void)frameskip;
	return false;
}
void gba_core_close(void) {}
void gba_core_reset(void) {}
void gba_core_set_keys(uint16_t mask) { (void)mask; }
void gba_core_set_options(bool color_correction, int frameskip) {
	(void)color_correction;
	(void)frameskip;
}
void gba_core_run_frame(uint16_t *out_rgb565_240x160, int16_t *out_audio_stereo_44k, int *out_audio_frames,
						bool fast_forward) {
	(void)out_rgb565_240x160;
	(void)out_audio_stereo_44k;
	(void)fast_forward;
	if (out_audio_frames) {
		*out_audio_frames = 0;
	}
}
bool gba_core_load_ram(const char *sav_path) {
	(void)sav_path;
	return false;
}
bool gba_core_save_ram(const char *sav_path) {
	(void)sav_path;
	return false;
}
uint32_t gba_core_ram_checksum(void) { return 0; }
bool gba_core_save_state(const char *state_path) {
	(void)state_path;
	return false;
}
bool gba_core_load_state(const char *state_path) {
	(void)state_path;
	return false;
}

#else

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "src/system/gba/gbadb.h"
#include "third_party/gpsp/libretro/libretro-common/include/libretro.h"

// 16.16 fixed-point step to resample gpSP's 32768 Hz output to 44100 Hz.
#define RESAMPLE_IN_RATE  32768ULL
#define RESAMPLE_OUT_RATE 44100ULL
#define RESAMPLE_STEP     ((RESAMPLE_IN_RATE << 16) / RESAMPLE_OUT_RATE) // 48697

static bool core_loaded;
static bool core_inited;
static char stored_bios_dir[512];
static int opt_bios_mode = GBA_BIOS_AUTO;
static bool opt_color_correction;
static int opt_frameskip;
static bool vars_dirty;

static uint16_t current_keys;

// Per-frame output pointers captured by video_cb / audio_batch_cb.
static uint16_t *cur_video_out;
static int16_t *cur_audio_out;
static int cur_audio_cap_frames;
static int cur_audio_frames;
static bool discard_audio;

// Resampler state carried across frames for click-free audio.
static int16_t rs_prev_l;
static int16_t rs_prev_r;
static bool rs_have_prev;
static uint32_t rs_phase; // 0..65535 fractional position within [prev, cur]

static void core_log(enum retro_log_level level, const char *fmt, ...) {
	if (level < RETRO_LOG_WARN) {
		return;
	}
	va_list ap;
	va_start(ap, fmt);
	fprintf(stderr, "gpsp: ");
	vfprintf(stderr, fmt, ap);
	va_end(ap);
}

static bool core_environ(unsigned cmd, void *data) {
	switch (cmd) {
	case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: {
		const char **dir = (const char **)data;
		if (dir) {
			*dir = stored_bios_dir[0] ? stored_bios_dir : NULL;
		}
		return stored_bios_dir[0] != '\0';
	}

	case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: {
		const char **dir = (const char **)data;
		const char *saves = gbadb_saves_dir();
		if (dir) {
			*dir = (saves && saves[0]) ? saves : NULL;
		}
		return saves && saves[0] != '\0';
	}

	case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
		const enum retro_pixel_format *fmt = (const enum retro_pixel_format *)data;
		return fmt && *fmt == RETRO_PIXEL_FORMAT_RGB565;
	}

	case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
		return true;

	case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: {
		bool *updated = (bool *)data;
		if (updated) {
			*updated = vars_dirty;
		}
		vars_dirty = false;
		return true;
	}

	case RETRO_ENVIRONMENT_GET_VARIABLE: {
		struct retro_variable *var = (struct retro_variable *)data;
		if (!var || !var->key) {
			return false;
		}
		if (strcmp(var->key, "gpsp_drc") == 0) {
			var->value = "enabled";
			return true;
		}
		if (strcmp(var->key, "gpsp_sound_rate") == 0) {
			var->value = "32768";
			return true;
		}
		if (strcmp(var->key, "gpsp_bios") == 0) {
			var->value = (opt_bios_mode == GBA_BIOS_BUILTIN) ? "builtin" : "auto";
			return true;
		}
		if (strcmp(var->key, "gpsp_boot_mode") == 0) {
			var->value = "game";
			return true;
		}
		if (strcmp(var->key, "gpsp_color_correction") == 0) {
			var->value = opt_color_correction ? "enabled" : "disabled";
			return true;
		}
		if (strcmp(var->key, "gpsp_frameskip") == 0) {
			var->value = (opt_frameskip > 0) ? "fixed_interval" : "disabled";
			return true;
		}
		if (strcmp(var->key, "gpsp_frameskip_interval") == 0) {
			if (opt_frameskip >= 2) {
				var->value = "2";
			} else if (opt_frameskip == 1) {
				var->value = "1";
			} else {
				var->value = "0";
			}
			return true;
		}
		if (strcmp(var->key, "gpsp_rtc") == 0) {
			var->value = "auto";
			return true;
		}
		if (strcmp(var->key, "gpsp_rtc_time_source") == 0) {
			var->value = "system";
			return true;
		}
		if (strcmp(var->key, "gpsp_frame_mixing") == 0) {
			var->value = "disabled";
			return true;
		}
		if (strcmp(var->key, "gpsp_serial") == 0) {
			var->value = "disabled";
			return true;
		}
		if (strcmp(var->key, "gpsp_rumble") == 0) {
			var->value = "disabled";
			return true;
		}
		if (strcmp(var->key, "gpsp_sprlim") == 0) {
			var->value = "disabled";
			return true;
		}
		return false;
	}

	case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: {
		struct retro_log_callback *cb = (struct retro_log_callback *)data;
		if (cb) {
			cb->log = core_log;
		}
		return true;
	}

	default:
		return false;
	}
}

static void core_video_refresh(const void *data, unsigned width, unsigned height, size_t pitch) {
	if (!data || !cur_video_out) {
		return;
	}
	unsigned copy_w = width < GBA_WIDTH ? width : GBA_WIDTH;
	unsigned copy_h = height < GBA_HEIGHT ? height : GBA_HEIGHT;
	const uint8_t *src = (const uint8_t *)data;
	for (unsigned y = 0; y < copy_h; y++) {
		memcpy(cur_video_out + y * GBA_WIDTH, src + y * pitch, copy_w * sizeof(uint16_t));
	}
}

static void core_audio_sample(int16_t left, int16_t right) {
	(void)left;
	(void)right;
}

static size_t core_audio_sample_batch(const int16_t *data, size_t frames) {
	if (!data || frames == 0 || discard_audio || !cur_audio_out || cur_audio_cap_frames <= 0) {
		return frames;
	}

	if (!rs_have_prev) {
		rs_prev_l = data[0];
		rs_prev_r = data[1];
		rs_have_prev = true;
		rs_phase = 0;
	}

	// `in_pos` indexes the current input sample (0 == rs_prev, 1..frames == data[0..frames-1]).
	size_t in_idx = 0;
	uint32_t frac = rs_phase;

	while (cur_audio_frames < cur_audio_cap_frames) {
		if (in_idx >= frames) {
			break;
		}
		int32_t l0 = (in_idx == 0) ? rs_prev_l : data[(in_idx - 1) * 2];
		int32_t r0 = (in_idx == 0) ? rs_prev_r : data[(in_idx - 1) * 2 + 1];
		int32_t l1 = data[in_idx * 2];
		int32_t r1 = data[in_idx * 2 + 1];

		int32_t out_l = l0 + (((l1 - l0) * (int32_t)frac) >> 16);
		int32_t out_r = r0 + (((r1 - r0) * (int32_t)frac) >> 16);
		if (out_l > 32767) out_l = 32767;
		if (out_l < -32768) out_l = -32768;
		if (out_r > 32767) out_r = 32767;
		if (out_r < -32768) out_r = -32768;

		cur_audio_out[cur_audio_frames * 2] = (int16_t)out_l;
		cur_audio_out[cur_audio_frames * 2 + 1] = (int16_t)out_r;
		cur_audio_frames++;

		uint32_t next = frac + (uint32_t)RESAMPLE_STEP;
		in_idx += next >> 16;
		frac = next & 0xFFFFu;
	}

	rs_prev_l = data[(frames - 1) * 2];
	rs_prev_r = data[(frames - 1) * 2 + 1];
	rs_phase = frac;
	return frames;
}

static void core_input_poll(void) {}

static int16_t keys_to_retropad_mask(uint16_t k) {
	int16_t m = 0;
	if (k & GBA_KEY_A)      m |= (1 << RETRO_DEVICE_ID_JOYPAD_A);
	if (k & GBA_KEY_B)      m |= (1 << RETRO_DEVICE_ID_JOYPAD_B);
	if (k & GBA_KEY_SELECT) m |= (1 << RETRO_DEVICE_ID_JOYPAD_SELECT);
	if (k & GBA_KEY_START)  m |= (1 << RETRO_DEVICE_ID_JOYPAD_START);
	if (k & GBA_KEY_RIGHT)  m |= (1 << RETRO_DEVICE_ID_JOYPAD_RIGHT);
	if (k & GBA_KEY_LEFT)   m |= (1 << RETRO_DEVICE_ID_JOYPAD_LEFT);
	if (k & GBA_KEY_UP)     m |= (1 << RETRO_DEVICE_ID_JOYPAD_UP);
	if (k & GBA_KEY_DOWN)   m |= (1 << RETRO_DEVICE_ID_JOYPAD_DOWN);
	if (k & GBA_KEY_R)      m |= (1 << RETRO_DEVICE_ID_JOYPAD_R);
	if (k & GBA_KEY_L)      m |= (1 << RETRO_DEVICE_ID_JOYPAD_L);
	return m;
}

static int16_t core_input_state(unsigned port, unsigned device, unsigned index, unsigned id) {
	if (port != 0 || device != RETRO_DEVICE_JOYPAD || index != 0) {
		return 0;
	}
	int16_t mask = keys_to_retropad_mask(__atomic_load_n(&current_keys, __ATOMIC_ACQUIRE));
	if (id == RETRO_DEVICE_ID_JOYPAD_MASK) {
		return mask;
	}
	if (id < 16) {
		return (mask & (1 << id)) ? 1 : 0;
	}
	return 0;
}

static void ensure_parent_dirs(const char *filepath) {
	if (!filepath || !filepath[0]) {
		return;
	}
	char buf[640];
	snprintf(buf, sizeof(buf), "%s", filepath);
	for (char *p = buf + 1; *p; p++) {
		if (*p == '/') {
			*p = '\0';
			mkdir(buf, 0755);
			*p = '/';
		}
	}
}

static bool write_file_safe(const char *path, const void *buf, size_t size) {
	ensure_parent_dirs(path);
	char tmp[640];
	snprintf(tmp, sizeof(tmp), "%s.tmp", path);
	FILE *fp = fopen(tmp, "wb");
	if (fp) {
		size_t written = fwrite(buf, 1, size, fp);
		int fflush_rc = fflush(fp);
		int fsync_rc = fsync(fileno(fp));
		int fclose_rc = fclose(fp);
		if (written == size && fflush_rc == 0 && fsync_rc == 0 && fclose_rc == 0) {
			if (rename(tmp, path) == 0) {
				return true;
			}
			// Some FAT32/exFAT mounts fail renaming over an existing target.
			unlink(path);
			if (rename(tmp, path) == 0) {
				return true;
			}
			fprintf(stderr, "gba_core: rename %s -> %s failed (%s), retrying direct write\n",
					tmp, path, strerror(errno));
		} else {
			fprintf(stderr, "gba_core: temp write %s failed (written=%zu/%zu err=%s)\n",
					tmp, written, size, strerror(errno));
		}
		unlink(tmp);
	}

	// Direct overwrite fallback for restrictive SD filesystem drivers.
	fp = fopen(path, "wb");
	if (!fp) {
		fprintf(stderr, "gba_core: open %s for write failed (%s)\n", path, strerror(errno));
		return false;
	}
	size_t written = fwrite(buf, 1, size, fp);
	int fflush_rc = fflush(fp);
	int fsync_rc = fsync(fileno(fp));
	int fclose_rc = fclose(fp);
	if (written != size || fflush_rc != 0 || fsync_rc != 0 || fclose_rc != 0) {
		fprintf(stderr, "gba_core: direct write %s failed (written=%zu/%zu err=%s)\n",
				path, written, size, strerror(errno));
		return false;
	}
	return true;
}

bool gba_core_open(const char *rom_path, const char *bios_dir, int bios_mode, bool color_correction, int frameskip) {
	if (!rom_path || !rom_path[0]) {
		return false;
	}
	if (core_loaded || core_inited) {
		gba_core_close();
	}

	snprintf(stored_bios_dir, sizeof(stored_bios_dir), "%s", bios_dir ? bios_dir : "");
	opt_bios_mode = (bios_mode == GBA_BIOS_BUILTIN) ? GBA_BIOS_BUILTIN : GBA_BIOS_AUTO;
	opt_color_correction = color_correction;
	opt_frameskip = (frameskip < 0) ? 0 : (frameskip > 2 ? 2 : frameskip);
	vars_dirty = false;
	__atomic_store_n(&current_keys, 0, __ATOMIC_RELEASE);

	rs_prev_l = 0;
	rs_prev_r = 0;
	rs_have_prev = false;
	rs_phase = 0;

	retro_set_environment(core_environ);
	retro_set_video_refresh(core_video_refresh);
	retro_set_audio_sample(core_audio_sample);
	retro_set_audio_sample_batch(core_audio_sample_batch);
	retro_set_input_poll(core_input_poll);
	retro_set_input_state(core_input_state);

	retro_init();
	core_inited = true;

	struct retro_game_info info;
	memset(&info, 0, sizeof(info));
	info.path = rom_path;

	if (!retro_load_game(&info)) {
		fprintf(stderr, "gba_core: retro_load_game failed for %s\n", rom_path);
		retro_deinit();
		core_inited = false;
		return false;
	}

	core_loaded = true;
	return true;
}

void gba_core_close(void) {
	if (core_loaded) {
		retro_unload_game();
		core_loaded = false;
	}
	if (core_inited) {
		retro_deinit();
		core_inited = false;
	}
	cur_video_out = NULL;
	cur_audio_out = NULL;
	cur_audio_cap_frames = 0;
	cur_audio_frames = 0;
	__atomic_store_n(&current_keys, 0, __ATOMIC_RELEASE);
}

void gba_core_reset(void) {
	if (core_loaded) {
		retro_reset();
	}
}

void gba_core_set_keys(uint16_t mask) {
	__atomic_store_n(&current_keys, mask, __ATOMIC_RELEASE);
}

void gba_core_set_options(bool color_correction, int frameskip) {
	int fs = (frameskip < 0) ? 0 : (frameskip > 2 ? 2 : frameskip);
	if (opt_color_correction != color_correction || opt_frameskip != fs) {
		opt_color_correction = color_correction;
		opt_frameskip = fs;
		vars_dirty = true;
	}
}

void gba_core_run_frame(uint16_t *out_rgb565_240x160, int16_t *out_audio_stereo_44k, int *out_audio_frames,
						bool fast_forward) {
	if (out_audio_frames) {
		*out_audio_frames = 0;
	}
	if (!core_loaded) {
		return;
	}

	cur_video_out = out_rgb565_240x160;
	cur_audio_out = out_audio_stereo_44k;
	cur_audio_cap_frames = out_audio_stereo_44k ? (GBA_AUDIO_MAX_SAMPLES / 2) : 0;
	cur_audio_frames = 0;

	if (fast_forward) {
		// Advance an extra frame silently to achieve ~2x speed without audio overflow.
		discard_audio = true;
		cur_video_out = NULL;
		retro_run();
		cur_video_out = out_rgb565_240x160;
		discard_audio = false;
	} else {
		discard_audio = false;
	}

	retro_run();

	if (out_audio_frames) {
		*out_audio_frames = cur_audio_frames;
	}
	cur_video_out = NULL;
	cur_audio_out = NULL;
}

bool gba_core_load_ram(const char *sav_path) {
	if (!core_loaded || !sav_path || !sav_path[0]) {
		return false;
	}
	uint8_t *ram = (uint8_t *)retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
	size_t ram_sz = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
	if (!ram || ram_sz == 0) {
		return false;
	}
	FILE *fp = fopen(sav_path, "rb");
	if (!fp) {
		return false;
	}
	memset(ram, 0xFF, ram_sz);
	size_t n = fread(ram, 1, ram_sz, fp);
	fclose(fp);
	fprintf(stderr, "gba_core: loaded %zu bytes RAM from %s\n", n, sav_path);
	return n > 0;
}

uint32_t gba_core_ram_checksum(void) {
	if (!core_loaded) {
		return 0;
	}
	const uint8_t *ram = (const uint8_t *)retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
	size_t ram_sz = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
	if (!ram || ram_sz == 0) {
		return 0;
	}
	uint32_t h = 2166136261u;
	for (size_t i = 0; i < ram_sz; i++) {
		h ^= ram[i];
		h *= 16777619u;
	}
	return h;
}

bool gba_core_save_ram(const char *sav_path) {
	if (!core_loaded || !sav_path || !sav_path[0]) {
		return false;
	}
	const uint8_t *ram = (const uint8_t *)retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
	size_t ram_sz = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
	if (!ram || ram_sz == 0) {
		return false;
	}

	// Skip creating empty .sav files for games that never write backup RAM.
	bool any_data = false;
	for (size_t i = 0; i < ram_sz; i++) {
		if (ram[i] != 0xFF) {
			any_data = true;
			break;
		}
	}
	if (!any_data && access(sav_path, F_OK) != 0) {
		return true;
	}
	bool ok = write_file_safe(sav_path, ram, ram_sz);
	if (!ok) {
		fprintf(stderr, "gba_core: save_ram failed for %s\n", sav_path);
	}
	return ok;
}

bool gba_core_save_state(const char *state_path) {
	if (!core_loaded || !state_path || !state_path[0]) {
		return false;
	}
	size_t sz = retro_serialize_size();
	if (sz == 0) {
		fprintf(stderr, "gba_core: retro_serialize_size returned 0\n");
		return false;
	}
	uint8_t *buf = (uint8_t *)malloc(sz);
	if (!buf) {
		fprintf(stderr, "gba_core: out of memory allocating %zu bytes for savestate\n", sz);
		return false;
	}
	bool ser_ok = retro_serialize(buf, sz);
	bool ok = ser_ok && write_file_safe(state_path, buf, sz);
	if (!ser_ok) {
		fprintf(stderr, "gba_core: retro_serialize failed (size=%zu)\n", sz);
	} else if (!ok) {
		fprintf(stderr, "gba_core: save_state write failed for %s\n", state_path);
	} else {
		fprintf(stderr, "gba_core: saved state (%zu bytes) -> %s\n", sz, state_path);
	}
	free(buf);
	return ok;
}

bool gba_core_load_state(const char *state_path) {
	if (!core_loaded || !state_path || !state_path[0]) {
		return false;
	}
	size_t sz = retro_serialize_size();
	if (sz == 0) {
		fprintf(stderr, "gba_core: load_state serialize_size=0\n");
		return false;
	}
	FILE *fp = fopen(state_path, "rb");
	if (!fp) {
		fprintf(stderr, "gba_core: cannot open state %s (%s)\n", state_path, strerror(errno));
		return false;
	}
	uint8_t *buf = (uint8_t *)malloc(sz);
	if (!buf) {
		fclose(fp);
		fprintf(stderr, "gba_core: out of memory loading state (%zu bytes)\n", sz);
		return false;
	}
	size_t n = fread(buf, 1, sz, fp);
	fclose(fp);
	if (n != sz) {
		fprintf(stderr, "gba_core: state %s size mismatch (read=%zu expected=%zu)\n", state_path, n, sz);
		free(buf);
		return false;
	}
	bool ok = retro_unserialize(buf, sz);
	if (!ok) {
		fprintf(stderr, "gba_core: retro_unserialize rejected %s\n", state_path);
	} else {
		fprintf(stderr, "gba_core: loaded state (%zu bytes) <- %s\n", sz, state_path);
	}
	free(buf);
	return ok;
}

#endif /* GBA_CORE */
