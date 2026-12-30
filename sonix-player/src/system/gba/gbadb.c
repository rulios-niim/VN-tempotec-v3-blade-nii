#include "gbadb.h"

#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

#define DIR_GBA       "Games/GBA"
#define DIR_COVER_ART "Cover Art"
#define DIR_BIOS      "Games/Bios"
#define DIR_SAVES     "Games/Saves"

#define GBA_ROM_MIN_SIZE (16 * 1024)
#define GBA_ROM_MAX_SIZE (32 * 1024 * 1024 + 1024)

static char root_path[GBAROM_PATH_MAX];
static pthread_mutex_t root_lock = PTHREAD_MUTEX_INITIALIZER;

void gbadb_set_root(const char *sd_root) {
	pthread_mutex_lock(&root_lock);
	snprintf(root_path, sizeof(root_path), "%s", sd_root ? sd_root : "");
	pthread_mutex_unlock(&root_lock);
}

const char *gbadb_bios_dir(void) {
	static char path[GBAROM_PATH_MAX + 32];
	pthread_mutex_lock(&root_lock);
	if (root_path[0]) {
		snprintf(path, sizeof(path), "%s/%s", root_path, DIR_BIOS);
	} else {
		path[0] = '\0';
	}
	pthread_mutex_unlock(&root_lock);
	return path;
}

const char *gbadb_saves_dir(void) {
	static char path[GBAROM_PATH_MAX + 32];
	pthread_mutex_lock(&root_lock);
	if (root_path[0]) {
		snprintf(path, sizeof(path), "%s/%s", root_path, DIR_SAVES);
	} else {
		path[0] = '\0';
	}
	pthread_mutex_unlock(&root_lock);
	return path;
}

static bool has_gba_ext(const char *name) {
	const char *dot = strrchr(name, '.');
	return dot && strcasecmp(dot, ".gba") == 0;
}

static void strip_ext(const char *filename, char *out, size_t out_sz) {
	snprintf(out, out_sz, "%s", filename);
	char *dot = strrchr(out, '.');
	if (dot) {
		*dot = '\0';
	}
}

static void find_cover_art(const char *gba_dir, const char *stem, char *out, size_t out_sz) {
	static const char *const exts[] = {".png", ".jpg", ".jpeg", ".PNG", ".JPG", ".JPEG"};
	out[0] = '\0';
	for (size_t i = 0; i < sizeof(exts) / sizeof(exts[0]); i++) {
		char cand[GBAROM_PATH_MAX + 64];
		int n = snprintf(cand, sizeof(cand), "%s/%s/%s%s", gba_dir, DIR_COVER_ART, stem, exts[i]);
		if (n > 0 && (size_t)n < sizeof(cand) && access(cand, R_OK) == 0) {
			snprintf(out, out_sz, "%s", cand);
			return;
		}
	}
}

static int compare_roms(const void *a, const void *b) {
	const gbarom_t *ra = (const gbarom_t *)a;
	const gbarom_t *rb = (const gbarom_t *)b;
	return strcasecmp(ra->name, rb->name);
}

bool gbadb_scan(gbarom_t **out_list, int *out_count) {
	if (!out_list || !out_count) {
		return false;
	}
	*out_list = NULL;
	*out_count = 0;

	char sd[GBAROM_PATH_MAX];
	pthread_mutex_lock(&root_lock);
	snprintf(sd, sizeof(sd), "%s", root_path);
	pthread_mutex_unlock(&root_lock);
	if (!sd[0]) {
		return false;
	}

	char gba_dir[GBAROM_PATH_MAX + 32];
	snprintf(gba_dir, sizeof(gba_dir), "%s/%s", sd, DIR_GBA);

	DIR *dp = opendir(gba_dir);
	if (!dp) {
		// Directory missing is an empty shelf, not a scan error.
		return true;
	}

	int cap = 16;
	int count = 0;
	gbarom_t *list = calloc((size_t)cap, sizeof(*list));
	if (!list) {
		closedir(dp);
		return false;
	}

	struct dirent *de;
	while ((de = readdir(dp)) != NULL) {
		if (de->d_name[0] == '.' || !has_gba_ext(de->d_name)) {
			continue;
		}
		char full[GBAROM_PATH_MAX + 64];
		int n = snprintf(full, sizeof(full), "%s/%s", gba_dir, de->d_name);
		if (n <= 0 || (size_t)n >= sizeof(full) || (size_t)n >= GBAROM_PATH_MAX) {
			continue;
		}
		struct stat st;
		if (stat(full, &st) != 0 || !S_ISREG(st.st_mode)) {
			continue;
		}
		if (st.st_size < GBA_ROM_MIN_SIZE || st.st_size > GBA_ROM_MAX_SIZE) {
			continue;
		}
		if (count >= cap) {
			int next_cap = cap * 2;
			gbarom_t *grown = realloc(list, (size_t)next_cap * sizeof(*list));
			if (!grown) {
				break;
			}
			list = grown;
			cap = next_cap;
		}
		gbarom_t *item = &list[count++];
		memset(item, 0, sizeof(*item));
		snprintf(item->path, sizeof(item->path), "%s", full);
		strip_ext(de->d_name, item->name, sizeof(item->name));
		find_cover_art(gba_dir, item->name, item->art_path, sizeof(item->art_path));
	}
	closedir(dp);

	if (count > 1) {
		qsort(list, (size_t)count, sizeof(*list), compare_roms);
	}
	if (count == 0) {
		free(list);
		list = NULL;
	}

	*out_list = list;
	*out_count = count;
	return true;
}

void gbadb_free(gbarom_t *list) { free(list); }
