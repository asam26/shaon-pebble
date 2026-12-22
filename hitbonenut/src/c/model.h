#pragma once

#include <pebble.h>

#include "common/hebrew_calendar.h"
#include "common/times.h"
#include "prayer_times.h"
#include "quotes.h"

#define MAX_PARASHOT 10

// Morning runs from dawn to the latest Shema, and night from nightfall to dawn.
typedef enum { PeriodMorning, PeriodDay, PeriodNight } Period;

typedef struct {
  int32_t shabbat;  // civil day number
  uint8_t parasha;
  bool doubled;  // read together with the next one
} ParashaWeek;

// Everything the watch remembers.
typedef struct {
  bool hebrew;
  bool israel;
  int night_hour;  // when the nightly update comes
  int32_t utc_offset;  // where the times are for
  Times times;
  BuzzPlan buzzes;

  ParashaWeek weeks[MAX_PARASHOT];
  size_t week_count;

  // Clockwise from true north, as Pebble angles.
  bool has_place;
  int32_t jerusalem;    // the direction of Jerusalem
  int32_t declination;  // the direction of magnetic north
} Model;

void model_load(Model *model);
void model_set_hebrew(Model *model, bool hebrew);
void model_set_zmanim(Model *model, const uint8_t *bytes, size_t length);
void model_set_quiet(Model *model, const uint8_t *bytes, size_t length);
void model_set_israel(Model *model, bool israel);
void model_set_night_hour(Model *model, int hour);
void model_set_parashot(Model *model, const uint8_t *bytes, size_t length);
void model_set_mizrach(Model *model, const uint8_t *bytes, size_t length);

// Remembers that a prayer has had its buzz for the day.
void model_mark_buzzed(Model *model, Prayer prayer, int32_t civil_day);

// True when the watch is missing something the phone should send, or will be soon.
bool model_needs_update(const Model *model, time_t now);

Period model_period(const Model *model, time_t now);

// The quote for the coming Torah portion. When two portions are read together,
// the first has Sunday to Tuesday and the second has the rest of the week.
// Returns NULL when the phone has not sent the portions.
const Quote *model_quote(const Model *model, time_t now);
