#ifndef SYSTEM_AUDIO_AMBIENT_H
#define SYSTEM_AUDIO_AMBIENT_H

#include <stdbool.h>

typedef enum {
	AMBIENT_WHITE = 0,
	AMBIENT_PINK,
	AMBIENT_BROWN,
	AMBIENT_RAIN,
	AMBIENT_CAMPFIRE,
	AMBIENT_COUNT,
} ambient_kind_t;

bool ambient_start(ambient_kind_t kind);
void ambient_stop(void);
bool ambient_running(void);

ambient_kind_t ambient_kind(void);
void ambient_set_kind(ambient_kind_t kind);

int ambient_gain_pct(void);
void ambient_set_gain_pct(int pct); // 10..100

int ambient_timer_mins(void);
void ambient_set_timer_mins(int mins); // 0=off, 15, 30, 60
int ambient_remaining_secs(void);      // 0 if timer off or stopped

#endif /* SYSTEM_AUDIO_AMBIENT_H */
