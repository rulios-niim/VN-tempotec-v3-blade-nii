#ifndef GBADB_H
#define GBADB_H

#include <stdbool.h>

#define GBAROM_PATH_MAX 512
#define GBAROM_NAME_MAX 128

typedef struct {
	char path[GBAROM_PATH_MAX];
	char name[GBAROM_NAME_MAX];
	char art_path[GBAROM_PATH_MAX];
} gbarom_t;

void gbadb_set_root(const char *sd_root);
const char *gbadb_bios_dir(void);
const char *gbadb_saves_dir(void);

// Scans `<sd>/Games/GBA` for `.gba` ROMs (16 KB .. 32 MB), populates optional
// cover art from `<sd>/Games/GBA/Cover Art/<stem>.{png,jpg,jpeg}`, and sorts
// alphabetically by display name.
bool gbadb_scan(gbarom_t **out_list, int *out_count);
void gbadb_free(gbarom_t *list);

#endif /* GBADB_H */
