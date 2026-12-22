#pragma once

#include <pebble.h>

// Drawing on the 260 by 260 round screen.

#define SCREEN_SIZE 260
#define CENTER 130

// A blank white screen, with black for everything drawn on it.
void draw_clear(GContext *ctx, const Layer *layer);

// Half the width of the screen at a row, counted from the center column.
int draw_half_width(int y);

// A line across the screen that stops `inset` pixels short of its edge.
void draw_rule(GContext *ctx, int y, int inset);

// A point `radius` pixels from the center. Angles are Pebble's: 0 at the top,
// clockwise.
GPoint draw_polar(int32_t angle, int radius);

void draw_sun(GContext *ctx, int x, int y, int radius);
