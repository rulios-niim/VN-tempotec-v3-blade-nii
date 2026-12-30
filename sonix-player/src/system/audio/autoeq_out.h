#ifndef SYSTEM_AUDIO_AUTOEQ_OUT_H
#define SYSTEM_AUDIO_AUTOEQ_OUT_H

#include <stdbool.h>

typedef enum {
	AUTOEQ_OUT_35MM = 0,
	AUTOEQ_OUT_44MM = 1,
	AUTOEQ_OUT_BT = 2,
	AUTOEQ_OUT_USB = 3,
	AUTOEQ_OUT_COUNT = 4,
} autoeq_out_slot_t;

bool autoeq_out_enabled(void);
void autoeq_out_set_enabled(bool on);

autoeq_out_slot_t autoeq_out_current(void);
const char *autoeq_out_get_binding(autoeq_out_slot_t slot);
void autoeq_out_set_binding(autoeq_out_slot_t slot, const char *spec);

// Applies the bound preset for `slot` immediately (returns true if something applied).
bool autoeq_out_apply(autoeq_out_slot_t slot);

// Polls active audio output; if changed and enabled, applies its EQ preset.
// Returns true when an automatic preset switch occurred.
bool autoeq_out_poll(void);

#endif /* SYSTEM_AUDIO_AUTOEQ_OUT_H */
