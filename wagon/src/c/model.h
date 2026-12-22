#pragma once

#include <pebble.h>

#include "common/times.h"
#include "stories.h"

// Everything the watch remembers.
typedef struct {
  bool hebrew;
  int night_hour;  // when the nightly update comes
  uint32_t told;   // a bit for each story already told, until all of them are
  int story;       // the last one told
  Times times;     // only the spans of Shabbat mode are used
} Model;

void model_load(Model *model);
void model_set_hebrew(Model *model, bool hebrew);
void model_set_night_hour(Model *model, int hour);
void model_set_quiet(Model *model, const uint8_t *bytes, size_t length);

// Picks a story that was not told yet. When all were told they start over.
void model_tell_story(Model *model);

// True when the candle lightings on the watch will soon run out.
bool model_needs_update(const Model *model, time_t now);

// The horses rest from candle lighting to nightfall.
bool model_resting(const Model *model, time_t now);
