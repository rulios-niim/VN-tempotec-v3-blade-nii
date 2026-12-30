#include "savethumb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
	char magic[4];
	uint16_t w;
	uint16_t h;
} savethumb_hdr_t;

static void thumb_path_for(const char *state_path, char *out, size_t out_sz) {
	snprintf(out, out_sz, "%s.thumb", state_path);
}

bool savethumb_save(const char *state_path, const uint16_t *src, int src_w, int src_h,
					int dst_w, int dst_h) {
	if (!state_path || !state_path[0] || !src || src_w <= 0 || src_h <= 0 || dst_w <= 0 || dst_h <= 0) {
		return false;
	}
	char path[600];
	thumb_path_for(state_path, path, sizeof(path));

	size_t pixels = (size_t)dst_w * (size_t)dst_h;
	uint16_t *buf = malloc(pixels * sizeof(uint16_t));
	if (!buf) return false;

	for (int dy = 0; dy < dst_h; dy++) {
		int sy = dy * src_h / dst_h;
		const uint16_t *srow = src + (size_t)sy * (size_t)src_w;
		uint16_t *drow = buf + (size_t)dy * (size_t)dst_w;
		for (int dx = 0; dx < dst_w; dx++) {
			int sx = dx * src_w / dst_w;
			drow[dx] = srow[sx];
		}
	}

	FILE *f = fopen(path, "wb");
	if (!f) {
		free(buf);
		return false;
	}
	savethumb_hdr_t hdr = {{'S', 'N', 'X', 'T'}, (uint16_t)dst_w, (uint16_t)dst_h};
	bool ok = fwrite(&hdr, sizeof(hdr), 1, f) == 1 && fwrite(buf, sizeof(uint16_t), pixels, f) == pixels;
	if (ok) {
		ok = (fflush(f) == 0 && fsync(fileno(f)) == 0);
	}
	fclose(f);
	free(buf);
	if (!ok) remove(path);
	return ok;
}

bool savethumb_load(const char *state_path, uint16_t *dst, int dst_w, int dst_h) {
	if (!state_path || !state_path[0] || !dst || dst_w <= 0 || dst_h <= 0) {
		return false;
	}
	char path[600];
	thumb_path_for(state_path, path, sizeof(path));

	FILE *f = fopen(path, "rb");
	if (!f) return false;

	savethumb_hdr_t hdr;
	size_t pixels = (size_t)dst_w * (size_t)dst_h;
	bool ok = fread(&hdr, sizeof(hdr), 1, f) == 1 &&
			  memcmp(hdr.magic, "SNXT", 4) == 0 &&
			  hdr.w == (uint16_t)dst_w && hdr.h == (uint16_t)dst_h &&
			  fread(dst, sizeof(uint16_t), pixels, f) == pixels;
	fclose(f);
	return ok;
}
