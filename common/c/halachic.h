#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

// Calendar math for the watchface. No Pebble calls here, so it also builds and
// runs on a computer (see test/).

#define MAX_SUN_DAYS 14
#define DAY_SECONDS 86400
#define DIAL_HOURS 24

typedef struct {
  time_t sunrise;
  time_t sunset;
} SunDay;

// The day or night that contains a moment.
typedef struct {
  bool is_day;
  time_t start;  // sunrise by day, sunset by night
  time_t end;    // sunset by day, sunrise by night
  // Sunrise and sunset of the nearest day, for drawing the two arcs.
  time_t sunrise;
  time_t sunset;
} SunPhase;

// Fills `phase` for `now`. Outside the stored days, the nearest stored day is
// repeated, so an unsynced watch drifts by a minute or so a day and never goes
// blank. Returns false when no days are stored.
bool sun_phase_at(const SunDay *days, size_t count, time_t now, SunPhase *phase);

// Position in the halachic day, in thousandths of an hour: 0 at sunrise, 12000
// at sunset, just under 24000 before the next sunrise.
int32_t halachic_millihours(const SunPhase *phase, time_t now);

// Digital halachic time in Hebrew letters, such as "ד:מד". Hours count from 1,
// and minute 0 shows as alef, as on the original Shaon.
void halachic_time_string(const SunPhase *phase, time_t now, char *buffer, size_t size);

// Hebrew numeral for 1 to 199.
void hebrew_numeral(int n, char *buffer, size_t size);

// "י״ב": a numeral with its marks, as in a date.
void hebrew_marked_numeral(int n, char *buffer, size_t size);

// Little-endian decoding of the byte array the phone sends.
size_t decode_sun_days(const uint8_t *bytes, size_t length, SunDay *days, size_t max);
