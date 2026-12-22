#pragma once

#include <pebble.h>

#include "common/draw.h"
#include "common/text.h"
#include "model.h"

// What every screen draws with.

typedef struct {
  TextFont he20, he22, he24, he28, he32, he36, he44, he80, he_letter;
  TextFont en15, en17, en19, en22, en_bold15, en_bold17, en_bold20, en_bold23, en_bold30, en_bold68;
} Fonts;

typedef struct {
  GContext *ctx;
  const Model *model;
  const Fonts *fonts;
  time_t now;
} Canvas;

void fonts_load(Fonts *fonts);
void fonts_unload(Fonts *fonts);

// Draws the Hebrew or the English, by the language in use, centered.
void canvas_text(const Canvas *canvas, int baseline, const char *hebrew, TextFont hebrew_font,
                 const char *english, TextFont english_font);

// Wraps a text to the curve of the screen between two rows, in the largest font
// that fits.
void canvas_flow(const Canvas *canvas, int top, int bottom, const char *hebrew, const char *english);

// Shown in place of a screen that has nothing to show yet.
void canvas_waiting_for_phone(const Canvas *canvas, const char *hebrew_reason, const char *english_reason);

// A small triangle that says there is more this way.
void canvas_caret(const Canvas *canvas, int y, bool up);
