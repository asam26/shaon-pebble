#pragma once

#include <pebble.h>

#include "common/text.h"
#include "model.h"
#include "ride.h"

// The drawing for each screen. Every one starts from a white screen with black
// ink.

typedef struct {
  TextFont he20, he24, he28, he36;
  TextFont en15, en17, en19, en_bold23;
  GBitmap *wagon[2];  // two steps of the horse
  GBitmap *tree;
  GBitmap *drift;
  GBitmap *town;
} Art;

void art_load(Art *art);
void art_unload(Art *art);

void screen_title(GContext *ctx, const Art *art, bool hebrew);
void screen_ride(GContext *ctx, const Art *art, const Ride *ride);
void screen_arrival(GContext *ctx, const Art *art, bool hebrew, const Story *story);

// Shown in place of everything else in Shabbat mode.
void screen_rest(GContext *ctx, const Art *art, bool hebrew);
