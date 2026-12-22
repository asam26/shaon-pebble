#pragma once

#include "common/halachic.h"

// Everything the phone sends, kept on the watch so the face works without it.
typedef struct {
  SunDay days[MAX_SUN_DAYS];
  size_t day_count;
  bool hebrew;
  int night_hour;  // when the nightly update comes
  time_t updated;  // the last one
  int32_t utc_offset;  // where the days are for
} Store;

void store_load(Store *store);

// Saves the bytes and decodes them into the store.
void store_set_sun(Store *store, const uint8_t *bytes, size_t length);
void store_set_hebrew(Store *store, bool hebrew);
void store_set_night_hour(Store *store, int hour);

// Whether to ask the phone now: once a night, so that the watch can be offline by
// day, or at any time when fewer than half the stored days are still ahead
// or the time zone has changed.
bool store_needs_data(const Store *store, time_t now);
