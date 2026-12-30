#ifndef SYSTEM_J2ME_H
#define SYSTEM_J2ME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define J2ME_NAME_MAX 128
#define J2ME_PATH_MAX 512

typedef struct {
	char name[J2ME_NAME_MAX];
	char path[J2ME_PATH_MAX];
	uint32_t size_kb;
} j2me_rom_t;

typedef enum {
	J2ME_KEYPAD_FULL_T9 = 0,     // D-Pad + Softkeys + OK + 0-9/*/#
	J2ME_KEYPAD_DPAD_SOFT = 1,   // D-Pad + Softkeys + OK
	J2ME_KEYPAD_MINIMAL = 2,     // D-Pad + OK only
	J2ME_KEYPAD_HIDDEN = 3,      // Hardware buttons only
	J2ME_KEYPAD_MODE_COUNT = 4,
} j2me_keypad_mode_t;

// Individual virtual button group bits in [j2me] vpad_mask (default 0x0F).
#define J2ME_VPAD_DPAD    (1 << 0)
#define J2ME_VPAD_SOFT    (1 << 1)
#define J2ME_VPAD_OK      (1 << 2)
#define J2ME_VPAD_NUMPAD  (1 << 3)
#define J2ME_VPAD_ALL     0x0F

typedef enum {
	J2ME_HW_VOL_UP = 0,
	J2ME_HW_VOL_DN,
	J2ME_HW_PREV,
	J2ME_HW_PLAY,
	J2ME_HW_NEXT,
	J2ME_HW_SLOT_COUNT,
} j2me_hw_slot_t;

typedef enum {
	J2ME_ACT_SYSTEM = 0,
	J2ME_ACT_FIRE_OK,
	J2ME_ACT_SOFT_L,
	J2ME_ACT_SOFT_R,
	J2ME_ACT_UP,
	J2ME_ACT_DOWN,
	J2ME_ACT_LEFT,
	J2ME_ACT_RIGHT,
	J2ME_ACT_KEY_0,
	J2ME_ACT_KEY_STAR,
	J2ME_ACT_KEY_HASH,
	J2ME_ACT_MENU_EXIT,
	J2ME_ACT_COUNT,
} j2me_hw_action_t;

// Virtual/keypad key identifiers mapped onto nano_j2me's NJ_KEY_* codes.
typedef enum {
	J2ME_KEY_NONE = 0,
	J2ME_KEY_0, J2ME_KEY_1, J2ME_KEY_2, J2ME_KEY_3, J2ME_KEY_4,
	J2ME_KEY_5, J2ME_KEY_6, J2ME_KEY_7, J2ME_KEY_8, J2ME_KEY_9,
	J2ME_KEY_STAR, J2ME_KEY_POUND,
	J2ME_KEY_UP, J2ME_KEY_DOWN, J2ME_KEY_LEFT, J2ME_KEY_RIGHT, J2ME_KEY_FIRE,
	J2ME_KEY_SOFT_LEFT, J2ME_KEY_SOFT_RIGHT, J2ME_KEY_CLEAR,
	J2ME_KEY_COUNT,
} j2me_key_t;

// Scans <sd_root>/Games/J2ME and <sd_root>/J2ME for .jar / .jad files.
int j2me_scan(const char *sd_root, j2me_rom_t *out, int max);

// Virtual keypad & screen settings.
int j2me_keypad_mode(void);
void j2me_set_keypad_mode(int mode);
int j2me_vpad_mask(void);
void j2me_set_vpad_mask(int mask);
int j2me_vpad_opacity_idx(void);
void j2me_set_vpad_opacity_idx(int idx);
int j2me_screen_mode(void);
void j2me_set_screen_mode(int mode);

// Hardware button mapping helpers.
j2me_hw_action_t j2me_hw_get(j2me_hw_slot_t slot);
void j2me_hw_set(j2me_hw_slot_t slot, j2me_hw_action_t action);
const char *j2me_hw_slot_name(j2me_hw_slot_t slot);
const char *j2me_hw_action_name(j2me_hw_action_t action);

// Raw evdev key interception hook called from system.c's input threads.
void j2me_set_input_capture(bool active, void (*on_menu)(void));
bool j2me_handle_raw_key(int linux_keycode, bool pressed);
void j2me_clear_hw_keys(void);

// Returns true when the built-in nano_j2me runtime (or external phoneme_kvm) is ready.
bool j2me_runtime_available(const char *sd_root, char *out_bin, size_t out_sz);

// Writes <sd_root>/Games/J2ME/.j2me_launch.cfg with active keymap & UI config.
bool j2me_write_launch_cfg(const char *sd_root, const char *jar_path);

// Legacy external launcher (kept for optional standalone phoneme_kvm override).
int j2me_launch(const char *sd_root, const char *jar_path);

// Built-in nano_j2me runtime lifecycle.
bool j2me_start(const char *sd_root, const char *rom_path, const char *title);
void j2me_stop(void);
bool j2me_running(void);
bool j2me_failed(void);
const char *j2me_title(void);

// Logical framebuffer produced by nano_j2me (RGB565).
int j2me_fb_w(void);
int j2me_fb_h(void);
bool j2me_present(void);
const uint16_t *j2me_screen(void);
uint32_t j2me_frame_count(void);

// Runtime input forwarding.
void j2me_post_key(int key_code, bool pressed);
// ev_type: 0=down, 1=up, 2=move; coordinates in logical framebuffer space.
void j2me_post_pointer(int ev_type, int x, int y);

// Pause / resume VM idle loop.
void j2me_set_paused(bool paused);
bool j2me_paused(void);

#endif /* SYSTEM_J2ME_H */
