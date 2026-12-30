#ifndef GBA_SYSTEM_H
#define GBA_SYSTEM_H

#include <stdbool.h>
#include <stdint.h>

#include "src/gba/gbacore.h"

#define GBA_TITLE_MAX 128

// Screen orientation in the 320x480 portrait panel coordinate space.
typedef enum {
	GBA_ORIENT_PORTRAIT = 0,      // Upright 0°
	GBA_ORIENT_LANDSCAPE_90 = 1,  // 90° CCW (top of GBA faces right edge)
	GBA_ORIENT_LANDSCAPE_270 = 2, // 270° CW (top of GBA faces left edge)
} gba_orient_t;

// Physical side buttons on TempoTec V3 Blaze.
typedef enum {
	GBA_HW_SLOT_VOL_UP = 0,
	GBA_HW_SLOT_VOL_DN,
	GBA_HW_SLOT_PREV,
	GBA_HW_SLOT_PLAY,
	GBA_HW_SLOT_NEXT,
	GBA_HW_SLOT_COUNT,
} gba_hw_slot_t;

// Assignable GBA actions for each physical side button.
typedef enum {
	GBA_HW_SYSTEM = 0, // Keep default system behavior (volume / transport)
	GBA_HW_L,
	GBA_HW_R,
	GBA_HW_A,
	GBA_HW_B,
	GBA_HW_START,
	GBA_HW_SELECT,
	GBA_HW_MENU,
	GBA_HW_FF, // Fast-forward (~2x while held)
	GBA_HW_COUNT,
} gba_hw_action_t;

// Hardware key mapping config & presets.
gba_hw_action_t gba_hw_get(gba_hw_slot_t slot);
void gba_hw_set(gba_hw_slot_t slot, gba_hw_action_t action);
void gba_hw_apply_preset(int preset_id); // 0=Standard, 1=BigScreen, 2=LandscapeAction
bool gba_hw_is_mapped_to(gba_hw_action_t action);
uint16_t gba_hw_action_bit(gba_hw_action_t action);

// Raw evdev key interception hook called from system.c's input threads.
void gba_set_input_capture(bool active, void (*on_menu)(void));
bool gba_handle_raw_key(int linux_keycode, bool pressed);
void gba_clear_hw_keys(void);

// Viewport sizing and rotation (call before gba_start or while stopped/paused).
void gba_set_viewport(int width, int height, gba_orient_t orient);
int gba_frame_w(void);
int gba_frame_h(void);
gba_orient_t gba_orient(void);

// Emulation lifecycle.
bool gba_start(const char *rom_path, const char *title);
void gba_stop(void);
bool gba_running(void);
bool gba_failed(void);
const char *gba_title(void);

// Scaled/rotated RGB565 output buffer for LVGL image descriptor.
bool gba_present(void);
const uint16_t *gba_screen(void);
uint32_t gba_frame_count(void);

// Input masks: touch (from gbinput or fallback) + host overlay + raw hw keys.
void gba_set_touch_keys(uint16_t mask);
void gba_set_key_overlay(uint16_t mask);

// Pause, mute, settings, and state requests.
void gba_set_paused(bool paused);
bool gba_paused(void);
void gba_set_muted(bool muted);
bool gba_muted(void);
void gba_refresh_settings(void);

void gba_request_savestate(void);
void gba_request_loadstate(void);
void gba_request_reset(void);
// Returns 1=saved, -1=save failed, 2=loaded, -2=load failed, 0=pending/none.
int gba_take_state_result(void);

// Loads the saved RGB565 thumbnail for the current game's save-state slot.
bool gba_load_state_thumb(uint16_t *dst, int w, int h);

#endif /* GBA_SYSTEM_H */
