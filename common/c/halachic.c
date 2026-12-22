#include "halachic.h"

#include <stdio.h>
#include <string.h>

#define SUN_DAY_BYTES 8

// The day `number` days after the first stored one. Before and after the stored
// days, the nearest one is repeated.
static SunDay prv_day(const SunDay *days, size_t count, int number) {
  const int last = (int)count - 1;
  const int nearest = number < 0 ? 0 : (number > last ? last : number);
  SunDay day = days[nearest];
  day.sunrise += (time_t)(number - nearest) * DAY_SECONDS;
  day.sunset += (time_t)(number - nearest) * DAY_SECONDS;
  return day;
}

bool sun_phase_at(const SunDay *days, size_t count, time_t now, SunPhase *phase) {
  if (count == 0) return false;

  // Days run from one solar midnight to the next, counted from the first.
  const time_t noon = days[0].sunrise + (days[0].sunset - days[0].sunrise) / 2;
  const time_t since_midnight = now - noon + DAY_SECONDS / 2;
  int number = (int)(since_midnight / DAY_SECONDS);
  if (since_midnight < 0) number--;

  const SunDay today = prv_day(days, count, number);
  phase->sunrise = today.sunrise;
  phase->sunset = today.sunset;
  if (now < today.sunrise) {
    phase->is_day = false;
    phase->start = prv_day(days, count, number - 1).sunset;
    phase->end = today.sunrise;
  } else if (now < today.sunset) {
    phase->is_day = true;
    phase->start = today.sunrise;
    phase->end = today.sunset;
  } else {
    phase->is_day = false;
    phase->start = today.sunset;
    phase->end = prv_day(days, count, number + 1).sunrise;
  }
  return phase->end > phase->start;
}

int32_t halachic_millihours(const SunPhase *phase, time_t now) {
  const int64_t length = phase->end - phase->start;
  int64_t elapsed = now - phase->start;
  if (elapsed < 0) elapsed = 0;
  if (elapsed >= length) elapsed = length - 1;
  return (int32_t)(elapsed * 12000 / length) + (phase->is_day ? 0 : 12000);
}

void hebrew_numeral(int n, char *buffer, size_t size) {
  static const char *const UNITS[] = {"", "א", "ב", "ג", "ד", "ה", "ו", "ז", "ח", "ט"};
  static const char *const TENS[] = {"", "י", "כ", "ל", "מ", "נ", "ס", "ע", "פ", "צ"};
  if (n < 1 || n > 199) {
    snprintf(buffer, size, "%s", "");
    return;
  }
  const char *hundred = n >= 100 ? "ק" : "";
  const int rest = n % 100;
  if (rest == 15) {
    snprintf(buffer, size, "%sטו", hundred);
  } else if (rest == 16) {
    snprintf(buffer, size, "%sטז", hundred);
  } else {
    snprintf(buffer, size, "%s%s%s", hundred, TENS[rest / 10], UNITS[rest % 10]);
  }
}

void halachic_time_string(const SunPhase *phase, time_t now, char *buffer, size_t size) {
  const int64_t length = phase->end - phase->start;
  int64_t elapsed = now - phase->start;
  if (elapsed < 0) elapsed = 0;
  if (elapsed >= length) elapsed = length - 1;
  const int minutes = (int)(elapsed * 12 * 60 / length);

  char hour[8];
  char minute[8];
  hebrew_numeral(minutes / 60 + 1, hour, sizeof(hour));
  hebrew_numeral(minutes % 60 ? minutes % 60 : 1, minute, sizeof(minute));
  snprintf(buffer, size, "%s:%s", hour, minute);
}

static time_t prv_read_time(const uint8_t *bytes) {
  return (time_t)((uint32_t)bytes[0] | (uint32_t)bytes[1] << 8 | (uint32_t)bytes[2] << 16 |
                  (uint32_t)bytes[3] << 24);
}

void hebrew_marked_numeral(int n, char *buffer, size_t size) {
  char numeral[8];
  hebrew_numeral(n, numeral, sizeof(numeral));
  // A letter is two bytes. The mark comes before the last one.
  const int length = strlen(numeral);
  if (length <= 2) {
    snprintf(buffer, size, "%s׳", numeral);
  } else {
    snprintf(buffer, size, "%.*s״%s", length - 2, numeral, numeral + length - 2);
  }
}

size_t decode_sun_days(const uint8_t *bytes, size_t length, SunDay *days, size_t max) {
  size_t count = 0;
  for (size_t at = 0; at + SUN_DAY_BYTES <= length && count < max; at += SUN_DAY_BYTES) {
    const SunDay day = {prv_read_time(bytes + at), prv_read_time(bytes + at + 4)};
    if (day.sunset > day.sunrise) days[count++] = day;
  }
  return count;
}
