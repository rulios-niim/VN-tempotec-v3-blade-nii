#ifndef GLASSBG_H
#define GLASSBG_H

#include <stdbool.h>
#include <stdint.h>

#include "lvgl/lvgl.h"

// The unified wallpaper background shared by Liquid Glass and the Home screen:
// the supplied abstract-glass art by default, or any JPEG/PNG chosen from the
// microSD card with optional interactive Crop & Resize (fit, zoom, pan).
// When Blurred Artwork mode is enabled and music with cover art is playing,
// the blurred album cover temporarily takes priority and reverts cleanly to
// the chosen wallpaper once playback pauses or stops.

#define GLASSBG_NAME_MAX 255
#define GLASSBG_PATH_MAX 512

// Crop & Resize fit modes.
#define GLASSBG_FIT_COVER 0
#define GLASSBG_FIT_CONTAIN 1

// The dim range, as a percentage of black laid over the picture. 0 is the
// picture at full strength (lightest); the default sits dark enough for white
// labels to read; the top of the range is nearly black.
#define GLASSBG_DIM_DEFAULT 70
#define GLASSBG_DIM_MAX 90

// Read the saved choice, crop settings, dim and blurred-artwork flag.
// Call once at startup, before glass_init().
void glassbg_init(void);

// Where the card is mounted. Called at startup and again when a card is
// attached; passing NULL or "" leaves the card unreachable. Safe to call off
// the interface thread: caches the root and queues a reload on the UI thread.
void glassbg_set_root(const char *card_root);

// The active card root, or "" when no card is mounted.
const char *glassbg_card_root(void);

// The active background every glass surface and the Home screen should draw:
// the blurred artwork of the playing track when that option is on and music is
// playing, else the user's custom/cropped wallpaper when loaded, else the
// supplied art. Never NULL.
const lv_image_dsc_t *glassbg_source(void);

// Optional random wallpaper rotation from /bg on screen wake (off by default).
bool glassbg_random_enabled(void);
void glassbg_set_random(bool on);
bool glassbg_pick_random(void);

// The blurred-artwork background: instead of the wallpaper, the menus, lists
// and Home screen sit on the current album's cover, blurred to the panel and
// darkened by the same dim control (under Liquid Glass). Off by default.
bool glassbg_artwork_enabled(void);
void glassbg_set_artwork(bool on);

// Make a panel-sized blurred buffer the artwork background: takes ownership of
// `px` and repaints. Interface thread. A NULL `px` is ignored.
void glassbg_install_artwork(uint8_t *px, int panel_w, int panel_h);

// Drop the artwork background and fall back to the wallpaper. Interface thread.
void glassbg_clear_artwork(void);

// The dim as an LVGL opacity (black recolor over the picture).
lv_opa_t glassbg_dim_opa(void);

// The dim as a percentage, for the slider.
int glassbg_dim_percent(void);

// Set the dim (clamped to the range), save it and repaint every glass surface.
// Interface thread.
void glassbg_set_dim(int percent);

// The same without saving: the live preview while the slider is dragged.
void glassbg_preview_dim(int percent);

// The chosen picture's display basename (e.g. "IMG_6627.JPG"), or "" when the
// supplied art is in use.
const char *glassbg_current_name(void);

// The chosen picture's relative path from the card root (e.g.
// "Screenshots/IMG_6627.JPG"), or "" when the supplied art is in use.
const char *glassbg_current_path(void);

// Read the saved Crop & Resize parameters (any output pointer may be NULL).
void glassbg_get_crop(int *fit, int *zoom, int *pan_x, int *pan_y);

// The legacy Wallpaper folder path, or "" when there is no card.
const char *glassbg_dir(void);

// The pictures in the Wallpaper folder, as file names, alphabetical.
int glassbg_list(char names[][GLASSBG_NAME_MAX + 1], int max);

// Decode a JPEG/PNG file into an RGB888 buffer sized comfortably for up to 3x
// crop zoom on the panel. Caller frees. Safe off the interface thread.
uint8_t *glassbg_decode_rgb(const char *full_path, int panel_w, int panel_h, int *out_w, int *out_h);

// Convert the built-in RGB565 glass_wallpaper_dsc into RGB888 so the default
// wallpaper can be cropped/zoomed identically to any SD card photo.
uint8_t *glassbg_default_to_rgb(int *out_w, int *out_h);

// Render `src` (RGB888) into `dst` (RGB565) with fit (cover/contain), zoom
// (100..300) and pan (-100..100). `bilinear == false` for fast live dragging,
// `bilinear == true` for smooth final output.
void glassbg_render_rgb565(const uint8_t *src, int sw, int sh, uint8_t *dst, int dw, int dh,
						   int fit_mode, int zoom, int pan_x, int pan_y, bool bilinear);

// Decode one picture to a panel-sized RGB565 buffer (cover crop, centred).
uint8_t *glassbg_decode_file(const char *path, int panel_w, int panel_h);

// Make a decoded buffer the wallpaper (legacy cover crop): takes ownership of
// `px`, saves `name` and repaints. Interface thread.
void glassbg_install(uint8_t *px, int panel_w, int panel_h, const char *name);

// Make a cropped buffer (or NULL to use the unmodified built-in art) the
// wallpaper: takes ownership of `px`, saves path + crop settings and repaints.
// Interface thread.
void glassbg_install_cropped(uint8_t *px, int panel_w, int panel_h, const char *rel_path,
							 int fit_mode, int zoom, int pan_x, int pan_y);

// Back to the supplied art: forget the choice and crop, free the picture,
// repaint. Interface thread.
void glassbg_reset(void);

// Decode and apply a relative card path (e.g. "bg/01_Milky_Way.jpg") at full
// cover crop, saving it to config and repainting. Empty path resets to default.
// Returns true on success. Interface thread.
bool glassbg_apply_rel_path(const char *rel_path);

// Read the chosen picture if one is pending (startup, or a card change).
// Interface thread.
void glassbg_sync(void);

#endif /* GLASSBG_H */
