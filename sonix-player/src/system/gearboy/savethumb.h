#ifndef SYSTEM_GEARBOY_SAVETHUMB_H
#define SYSTEM_GEARBOY_SAVETHUMB_H

#include <stdbool.h>
#include <stdint.h>

// Saves a downsampled RGB565 thumbnail beside a save-state file (<path>.thumb).
// Format: 4-byte magic "SNXT", uint16_t width, uint16_t height, w*h*2 RGB565 bytes.
bool savethumb_save(const char *state_path, const uint16_t *src, int src_w, int src_h,
					int dst_w, int dst_h);

// Loads a saved thumbnail into caller-provided `dst` (dst_w * dst_h uint16_t pixels).
bool savethumb_load(const char *state_path, uint16_t *dst, int dst_w, int dst_h);

#endif /* SYSTEM_GEARBOY_SAVETHUMB_H */
