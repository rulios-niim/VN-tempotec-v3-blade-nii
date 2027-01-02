#ifndef FWUPDATE_H
#define FWUPDATE_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

// Dedicated full-screen "Update firmware" page:
//   chooser     two centered buttons (OTA Update / From microSD)
//   overlay     full-height scrollable content (checking, release notes up to
//               OTA_NOTES_MAX, download progress, SD .upt picker, confirm/error)
//               with pinned bottom action buttons (Update / Back)
//
// The screen stays awake while this page is visible.

extern lv_obj_t *fwupdate_screen;

void fwupdate_init(gui_config_t *cfg);
void fwupdate_show(void);

// Opens the firmware update page and immediately begins downloading the release
// already stored in ota_release() (from a finished OTA_OK check).
void fwupdate_start_download(void);

// Opens the firmware update page showing the already-found release notes (or
// starts a fresh check if none is loaded).
void fwupdate_show_release(void);

#endif /* FWUPDATE_H */
