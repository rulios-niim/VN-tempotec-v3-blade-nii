#ifndef PODCASTOPML_H
#define PODCASTOPML_H

#include "lvgl/lvgl.h"
#include "src/gui/shell/gui.h"

// Following podcasts from an OPML file, and writing the followed ones to one.
//
// Import looks for .opml files in the card's root and in its Podcast folder.
// Export writes the followed podcasts to <card>/Podcast/Sonix.opml.

void podcastopml_init(gui_config_t *cfg);
void podcastopml_open_import(void);
void podcastopml_export(void);

#endif /* PODCASTOPML_H */
