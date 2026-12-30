#include "ambient.h"

#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "src/system/audio/audio.h"
#include "src/system/bluetooth/btreceiver.h"
#include "src/system/core/config.h"
#include "src/system/core/utils.h"
#include "src/system/streaming/radio.h"

#define AMB_RATE 44100
#define AMB_CHUNK 512
#define AMB_BUFFER_MS 60
#define AMB_FADE_SECS 5

static pthread_t amb_thread;
static bool amb_live;
static volatile bool amb_stop_flag;
static volatile int amb_kind = AMBIENT_PINK;
static volatile int amb_gain_pct = 65;
static volatile int amb_timer_mins = 0;
static volatile time_t amb_end_epoch = 0;

static uint32_t rng_state = 0xA341316Cu;

static inline float rand_signed(void) {
	uint32_t x = rng_state;
	x ^= x << 13;
	x ^= x >> 17;
	x ^= x << 5;
	rng_state = x;
	return ((int32_t)(x >> 8) / 8388608.0f) - 1.0f;
}

static inline int16_t clamp_s16(float x) {
	if (x > 1.0f) x = 1.0f;
	else if (x < -1.0f) x = -1.0f;
	return (int16_t)(x * 32000.0f);
}

static void *ambient_worker(void *unused) {
	(void)unused;
	if (audio_get_status() == AUDIO_STATUS_PLAYING || radio_is_playing() || radio_is_connecting()) {
		amb_live = false;
		return NULL;
	}
	bool open = false;
	for (int i = 0; i < 3 && !amb_stop_flag && !open; i++) {
		open = audio_external_begin_latency(AMB_RATE, 2, 16, AMB_BUFFER_MS);
	}
	if (!open) {
		fprintf(stderr, "ambient: audio output unavailable\n");
		amb_live = false;
		return NULL;
	}
	thread_be_realtime("ambient", 10);

	// Paul Kellet pink noise state (L/R)
	float b0[2] = {0}, b1[2] = {0}, b2[2] = {0}, b3[2] = {0}, b4[2] = {0}, b5[2] = {0}, b6[2] = {0};
	// Brown integrator state (L/R)
	float brown[2] = {0};
	// Raindrop & campfire crackle envelope state
	float drop_env[2] = {0};
	float crack_env[2] = {0};
	float ember_lp[2] = {0};

	int16_t buf[AMB_CHUNK * 2];

	while (!amb_stop_flag) {
		if (audio_get_status() == AUDIO_STATUS_PLAYING || radio_is_playing() || radio_is_connecting() ||
			btreceiver_is_streaming()) {
			break;
		}
		float fade = 1.0f;
		time_t end_t = amb_end_epoch;
		if (end_t > 0) {
			time_t now = time(NULL);
			long rem = (long)(end_t - now);
			if (rem <= 0) {
				break;
			}
			if (rem < AMB_FADE_SECS) {
				fade = (float)rem / (float)AMB_FADE_SECS;
			}
		}

		int kind = amb_kind;
		float gain = ((float)amb_gain_pct / 100.0f) * fade;

		for (int i = 0; i < AMB_CHUNK; i++) {
			float out[2] = {0.0f, 0.0f};
			for (int ch = 0; ch < 2; ch++) {
				float w = rand_signed();
				// Pink noise (Paul Kellet)
				b0[ch] = 0.99886f * b0[ch] + w * 0.0555179f;
				b1[ch] = 0.99332f * b1[ch] + w * 0.0750759f;
				b2[ch] = 0.96900f * b2[ch] + w * 0.1538520f;
				b3[ch] = 0.86650f * b3[ch] + w * 0.3104856f;
				b4[ch] = 0.55000f * b4[ch] + w * 0.5329522f;
				b5[ch] = -0.7616f * b5[ch] - w * 0.0168980f;
				float pink = (b0[ch] + b1[ch] + b2[ch] + b3[ch] + b4[ch] + b5[ch] + b6[ch] + w * 0.5362f) * 0.11f;
				b6[ch] = w * 0.115926f;

				// Brown noise
				brown[ch] = (brown[ch] + 0.02f * w) / 1.02f;
				float brn = brown[ch] * 3.0f;

				if (kind == AMBIENT_WHITE) {
					out[ch] = w * 0.35f;
				} else if (kind == AMBIENT_PINK) {
					out[ch] = pink * 0.65f;
				} else if (kind == AMBIENT_BROWN) {
					out[ch] = brn * 0.65f;
				} else if (kind == AMBIENT_RAIN) {
					// Soft steady rain bed + occasional stereo droplet bursts
					if ((rng_state & 0x1FFF) == 7) {
						drop_env[ch] = 0.45f + 0.35f * (rand_signed() * 0.5f + 0.5f);
					}
					drop_env[ch] *= 0.9955f;
					out[ch] = pink * 0.45f + brn * 0.25f + w * drop_env[ch] * 0.28f;
				} else {
					// Campfire: warm low rumble + sparse sharp crackle pops
					ember_lp[ch] = ember_lp[ch] * 0.985f + brn * 0.015f;
					if ((rng_state & 0x7FFF) == 13) {
						crack_env[ch] = 0.8f + 0.2f * rand_signed();
					}
					crack_env[ch] *= 0.965f;
					out[ch] = ember_lp[ch] * 1.1f + pink * 0.12f + w * crack_env[ch] * 0.45f;
				}
			}
			buf[i * 2 + 0] = clamp_s16(out[0] * gain);
			buf[i * 2 + 1] = clamp_s16(out[1] * gain);
		}
		if (audio_external_write(buf, AMB_CHUNK) <= 0) {
			usleep(10000);
		}
	}

	audio_external_end();
	amb_end_epoch = 0;
	amb_live = false;
	return NULL;
}

bool ambient_start(ambient_kind_t kind) {
	if (kind < 0 || kind >= AMBIENT_COUNT) kind = AMBIENT_PINK;
	amb_kind = (int)kind;
	config_set_int("ambient", "kind", (int)kind);
	amb_gain_pct = (int)config_get_int("ambient", "gain", amb_gain_pct);
	if (amb_gain_pct < 10) amb_gain_pct = 10;
	if (amb_gain_pct > 100) amb_gain_pct = 100;
	config_save();

	if (amb_live) {
		if (amb_timer_mins > 0) amb_end_epoch = time(NULL) + (time_t)amb_timer_mins * 60;
		return true;
	}
	amb_stop_flag = false;
	if (amb_timer_mins > 0) {
		amb_end_epoch = time(NULL) + (time_t)amb_timer_mins * 60;
	} else {
		amb_end_epoch = 0;
	}
	amb_live = true;
	if (pthread_create(&amb_thread, NULL, ambient_worker, NULL) != 0) {
		amb_live = false;
		amb_end_epoch = 0;
		return false;
	}
	pthread_detach(amb_thread);
	return true;
}

void ambient_stop(void) {
	amb_stop_flag = true;
	amb_end_epoch = 0;
}

bool ambient_running(void) { return amb_live; }

ambient_kind_t ambient_kind(void) {
	int k = (int)config_get_int("ambient", "kind", amb_kind);
	if (k < 0 || k >= AMBIENT_COUNT) k = AMBIENT_PINK;
	amb_kind = k;
	return (ambient_kind_t)k;
}

void ambient_set_kind(ambient_kind_t kind) {
	if (kind < 0 || kind >= AMBIENT_COUNT) kind = AMBIENT_PINK;
	amb_kind = (int)kind;
	config_set_int("ambient", "kind", (int)kind);
	config_save();
}

int ambient_gain_pct(void) {
	int g = (int)config_get_int("ambient", "gain", amb_gain_pct);
	if (g < 10) g = 10;
	if (g > 100) g = 100;
	amb_gain_pct = g;
	return g;
}

void ambient_set_gain_pct(int pct) {
	if (pct < 10) pct = 10;
	if (pct > 100) pct = 100;
	amb_gain_pct = pct;
	config_set_int("ambient", "gain", pct);
	config_save();
}

int ambient_timer_mins(void) { return amb_timer_mins; }

void ambient_set_timer_mins(int mins) {
	if (mins < 0) mins = 0;
	amb_timer_mins = mins;
	if (amb_live) {
		amb_end_epoch = mins > 0 ? time(NULL) + (time_t)mins * 60 : 0;
	}
}

int ambient_remaining_secs(void) {
	if (!amb_live || amb_end_epoch <= 0) return 0;
	long rem = (long)(amb_end_epoch - time(NULL));
	return rem > 0 ? (int)rem : 0;
}
