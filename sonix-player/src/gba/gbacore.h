#ifndef GBA_CORE_H
#define GBA_CORE_H

#include <stdbool.h>
#include <stdint.h>

// Game Boy Advance native screen geometry and output audio rate for ALSA.
#define GBA_WIDTH 240
#define GBA_HEIGHT 160
#define GBA_AUDIO_RATE 44100
// Interleaved stereo int16_t values (up to 2048 stereo frames per call).
#define GBA_AUDIO_MAX_SAMPLES 4096

// GBA keypad bitmask (matches libretro/gba order plus virtual fast-forward).
#define GBA_KEY_A      (1u << 0)
#define GBA_KEY_B      (1u << 1)
#define GBA_KEY_SELECT (1u << 2)
#define GBA_KEY_START  (1u << 3)
#define GBA_KEY_RIGHT  (1u << 4)
#define GBA_KEY_LEFT   (1u << 5)
#define GBA_KEY_UP     (1u << 6)
#define GBA_KEY_DOWN   (1u << 7)
#define GBA_KEY_R      (1u << 8)
#define GBA_KEY_L      (1u << 9)
#define GBA_KEY_FF     (1u << 10)

// BIOS selection mode.
#define GBA_BIOS_AUTO    0
#define GBA_BIOS_BUILTIN 1

// Opens a ROM via libretro/gpsp. Returns false on failure.
// `bios_dir` is the directory searched for an optional `gba_bios.bin`
// (falls back automatically to the built-in open-source GBA BIOS).
bool gba_core_open(const char *rom_path, const char *bios_dir, int bios_mode, bool color_correction, int frameskip);

// Unloads the active ROM and releases gpSP allocations (including JIT cache).
void gba_core_close(void);

// Resets the emulated GBA console.
void gba_core_reset(void);

// Updates the active GBA button mask.
void gba_core_set_keys(uint16_t mask);

// Updates runtime video/performance options (takes effect on the next frame).
void gba_core_set_options(bool color_correction, int frameskip);

// Runs one emulated frame (or two when `fast_forward` is true).
// Writes RGB565 pixels (240x160) to `out_rgb565_240x160` if a new frame was
// produced (skipped frames leave the buffer untouched).
// Writes resampled 44100 Hz stereo PCM frames to `out_audio_stereo_44k` and
// stores the produced stereo frame count in `*out_audio_frames`.
void gba_core_run_frame(uint16_t *out_rgb565_240x160, int16_t *out_audio_stereo_44k, int *out_audio_frames,
						bool fast_forward);

// Battery-backed cartridge SRAM/Flash/EEPROM persistence.
bool gba_core_load_ram(const char *sav_path);
bool gba_core_save_ram(const char *sav_path);
uint32_t gba_core_ram_checksum(void);

// Full emulator save state persistence.
bool gba_core_save_state(const char *state_path);
bool gba_core_load_state(const char *state_path);

#endif /* GBA_CORE_H */
