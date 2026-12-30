#ifndef GUI_PET_PETSKIN_H
#define GUI_PET_PETSKIN_H

#include <stdbool.h>

#include "lvgl/lvgl.h"

#define PETSKIN_MAX 24
#define PETSKIN_ID_MAX 48
#define PETSKIN_LABEL_MAX 48
#define PETSKIN_MAX_FRAMES 4

typedef enum {
	PETSKIN_ANIM_IDLE = 0,
	PETSKIN_ANIM_WALK = 1,
	PETSKIN_ANIM_HAPPY = 2,
	PETSKIN_ANIM_SLEEP = 3,
	PETSKIN_ANIM_COUNT = 4,
} petskin_anim_t;

typedef enum {
	PETSKIN_MODE_PIXEL = 0, // Crisp nearest-neighbor integer-scaled pixel art
	PETSKIN_MODE_HD = 1,    // Direct full-res HD PNG sprite (lazy-loaded per frame)
} petskin_mode_t;

// Initializes skin registry and remembers SD card root.
// Syncs sd_pack/Pets/ (pikachu/, doraemon/, kanna/, README.txt) once per card marker.
void petskin_init(const char *sd_root);

// Rescans <SD>/Pets/<folder>/ for pet.ini or sprite/animation PNG skins.
void petskin_rescan(void);

// Lists available skins (Pikachu fallback + all SD card pets).
int petskin_count(void);
const char *petskin_id(int index);
const char *petskin_label(int index);

// Active skin selection (saved in [pet] skin).
const char *petskin_active_id(void);
bool petskin_select(const char *id);
bool petskin_is_pikachu(void);
bool petskin_is_hd(void);

// Computes optimal display size (and integer scale_k for pixel skins) for the
// active skin based on the user's size setting (0=Small, 1=Medium, 2=Large).
void petskin_display_size(int size_mode, bool large_screen, bool is_baby,
						  int *out_w, int *out_h, int *out_k);

// Returns ARGB8888 image descriptor for the requested animation frame.
// For HD skins, renders directly from full native PNG resolution into target_w x target_h.
// For pixel skins, applies crisp integer nearest-neighbor scaling by scale_k.
const lv_image_dsc_t *petskin_frame_sized(int target_w, int target_h, int scale_k,
										  petskin_anim_t anim, int frame_idx, bool flip_x);

// Legacy convenience wrappers.
const lv_image_dsc_t *petskin_frame(int scale_k, petskin_anim_t anim, int frame_idx, bool flip_x);
const lv_image_dsc_t *petskin_image(int scale_k);

// Number of frames available for `anim` on the currently loaded skin (falls back cleanly if 0).
int petskin_frame_count(petskin_anim_t anim);

// Native grid dimensions of the currently loaded skin (e.g. 48x48 Kanna, 37x40 Pikachu/Doraemon).
int petskin_native_w(void);
int petskin_native_h(void);

// Frees the active pet's native frames and scaled RAM buffers (called on screen unload).
void petskin_unload(void);

// Copies sd_pack/Pets/ into <SD>/Pets/.
// When force is false, only syncs once per card (via .v3_pets_synced_v3).
// Returns number of files written, 0 if skipped, or -1 if no SD card.
int petskin_export_samples(bool force);

#endif /* GUI_PET_PETSKIN_H */
