#include "autoeq_out.h"

#include <stdio.h>
#include <string.h>

#include "src/system/audio/alsa-controls.h"
#include "src/system/audio/eq.h"
#include "src/system/audio/usbdac.h"
#include "src/system/bluetooth/bluetooth.h"
#include "src/system/core/config.h"

static const char *const SLOT_KEYS[AUTOEQ_OUT_COUNT] = {
	"slot_35mm", "slot_44mm", "slot_bt", "slot_usb",
};

static int last_slot = -1;

bool autoeq_out_enabled(void) {
	return config_get_bool("output_eq", "enabled", false);
}

void autoeq_out_set_enabled(bool on) {
	config_set_bool("output_eq", "enabled", on);
	config_save();
	if (on) {
		last_slot = -1;
		autoeq_out_poll();
	}
}

autoeq_out_slot_t autoeq_out_current(void) {
	if (bluetooth_audio_active()) return AUTOEQ_OUT_BT;
	if (usbdac_is_active()) return AUTOEQ_OUT_USB;
	if (headphone_jack_state() == JACK_BALANCED) return AUTOEQ_OUT_44MM;
	return AUTOEQ_OUT_35MM;
}

const char *autoeq_out_get_binding(autoeq_out_slot_t slot) {
	if (slot < 0 || slot >= AUTOEQ_OUT_COUNT) return "";
	const char *v = config_get("output_eq", SLOT_KEYS[slot], "");
	return v ? v : "";
}

void autoeq_out_set_binding(autoeq_out_slot_t slot, const char *spec) {
	if (slot < 0 || slot >= AUTOEQ_OUT_COUNT) return;
	config_set("output_eq", SLOT_KEYS[slot], spec ? spec : "");
	config_save();
}

bool autoeq_out_apply(autoeq_out_slot_t slot) {
	const char *spec = autoeq_out_get_binding(slot);
	if (!spec || !spec[0]) return false;

	if (strcmp(spec, "flat") == 0) {
		eq_reset();
		eq_set_enabled(false);
		return true;
	}
	if (strncmp(spec, "def:", 4) == 0) {
		const char *name = spec + 4;
		for (int i = 0; i < EQ_DEFAULT_PRESET_COUNT; i++) {
			if (strcmp(EQ_DEFAULT_PRESETS[i].name, name) == 0) {
				eq_apply_preset(&EQ_DEFAULT_PRESETS[i]);
				eq_set_enabled(true);
				return true;
			}
		}
		return false;
	}
	if (strncmp(spec, "geq:", 4) == 0) {
		if (eq_preset_load(spec + 4)) {
			eq_set_enabled(true);
			return true;
		}
		return false;
	}
	if (strncmp(spec, "peq:", 4) == 0) {
		int ignored = 0;
		if (peq_preset_load(spec + 4, &ignored)) {
			peq_set_enabled(true);
			return true;
		}
		return false;
	}
	if (strncmp(spec, "mseb:", 5) == 0) {
		if (mseb_preset_load(spec + 5)) {
			mseb_set_enabled(true);
			return true;
		}
		return false;
	}
	return false;
}

bool autoeq_out_poll(void) {
	int cur = (int)autoeq_out_current();
	if (cur == last_slot) return false;
	last_slot = cur;
	if (!autoeq_out_enabled()) return false;
	return autoeq_out_apply((autoeq_out_slot_t)cur);
}
