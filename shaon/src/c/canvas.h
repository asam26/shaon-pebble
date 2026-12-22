#pragma once

#include <pebble.h>

#include "common/draw.h"
#include "common/text.h"
#include "model.h"

// What every screen draws with.

typedef struct {
  TextFont he20, he24, he28, he34, he44, he70, he_letter;
  TextFont en15, en_bold15, en_bold20, en_bold28, en_bold44, en_bold62;
} Fonts;

typedef struct {
  GContext *ctx;
  const Model *model;
  const Fonts *fonts;
  time_t now;
} Canvas;

void fonts_load(Fonts *fonts);
void fonts_unload(Fonts *fonts);

// Draws the Hebrew or the English, by the language in use, centered on `x`.
void canvas_text_at(const Canvas *canvas, int x, int baseline, const char *hebrew, TextFont hebrew_font,
                    const char *english, TextFont english_font);
void canvas_text(const Canvas *canvas, int baseline, const char *hebrew, TextFont hebrew_font,
                 const char *english, TextFont english_font);

// The ring's Hebrew direction is counterclockwise, like the text.
int32_t canvas_ring_angle(const Canvas *canvas, int32_t angle);

// Shown in place of a screen that has nothing to show yet.
void canvas_message(const Canvas *canvas, const char *const hebrew[2], const char *const english[2]);
void canvas_waiting_for_phone(const Canvas *canvas);

// "4:15 PM", or Hebrew letters in halachic hours.
void format_time(const Canvas *canvas, time_t moment, bool with_am_pm, char *buffer, size_t size);

// "in 3 days", "tomorrow", "today".
void format_days_away(bool hebrew, int days, char *buffer, size_t size);

// "Sun" or "א׳", counted from Sunday as 0.
const char *weekday_name(int weekday, bool hebrew);

const char *hebrew_month_name(HebrewDate date, bool hebrew);
