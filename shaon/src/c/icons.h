#pragma once

#include "canvas.h"

void icon_sky(const Canvas *canvas, Sky sky, int x, int y, int radius);

// A candle standing on `y`, 76 pixels tall with its flame.
void icon_candle(const Canvas *canvas, int x, int y);

void icon_footprint(const Canvas *canvas, int x, int y);
