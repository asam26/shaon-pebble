#pragma once

#include <pebble.h>

#include "store.h"

void dial_init(void);
void dial_deinit(void);

// Draws the whole face for `now`.
void dial_draw(GContext *ctx, GRect bounds, const Store *store, time_t now, int battery_percent);
