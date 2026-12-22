#pragma once

#include "canvas.h"

// The drawing for each screen. Every one starts from a white screen with black
// ink.
void screen_zmanim(const Canvas *canvas);
void screen_calendar(const Canvas *canvas);
void screen_omer(const Canvas *canvas);
void screen_moon(const Canvas *canvas);
void screen_month(const Canvas *canvas);
void screen_weather(const Canvas *canvas);
void screen_steps(const Canvas *canvas);
void screen_stopwatch(const Canvas *canvas);
void screen_utilities(const Canvas *canvas);

// The candle lighting reminder, `minutes` before.
void screen_candles(const Canvas *canvas, int minutes, time_t candles);
