#pragma once

#include <pebble.h>

// Text placed by its baseline. Hebrew is set letter by letter from the right, so
// it does not depend on the firmware's own right-to-left support. A string is
// either all Hebrew or all English: digits inside Hebrew would come out backward.

typedef struct {
  GFont font;
  int size;  // the number in the font's resource name
} TextFont;

typedef enum { TextCenter, TextLeft, TextRight } TextAlign;

TextFont text_font_load(uint32_t resource, int size);
void text_font_unload(TextFont *font);

int text_width(const char *text, TextFont font);

// `x` is the middle, the left end or the right end, by `align`.
void text_draw(GContext *ctx, const char *text, TextFont font, int x, int baseline, TextAlign align);
