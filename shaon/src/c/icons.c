#include "icons.h"

static void prv_fill_oval(GContext *ctx, int left, int top, int right, int bottom) {
  const int width = right - left + 1;
  const int height = bottom - top + 1;
  for (int row = 0; row < height; row++) {
    const int dy = 2 * row + 1 - height;
    int half = 0;
    // Inside while (x / half width)² + (y / half height)² is at most 1.
    while ((2 * half + 1) * (2 * half + 1) * height * height + dy * dy * width * width <=
           width * width * height * height) {
      half++;
    }
    if (half) graphics_fill_rect(ctx, GRect(left + width / 2 - half, top + row, half * 2, 1), 0, GCornerNone);
  }
}

// Three round puffs on a flat base, once in black and once in white inside it.
static void prv_draw_cloud(const Canvas *canvas, int x, int y, int radius) {
  GContext *ctx = canvas->ctx;
  const int line = radius > 16 ? 2 : 1;
  for (int inset = 0; inset <= line; inset += line) {
    graphics_context_set_fill_color(ctx, inset ? GColorWhite : GColorBlack);
    const int top = y + radius / 10 + inset;
    const int bottom = y + radius / 2 - inset;
    graphics_fill_rect(ctx, GRect(x - radius * 42 / 100, top, radius * 92 / 100, bottom - top + 1), 0, GCornerNone);
    graphics_fill_circle(ctx, GPoint(x - radius * 42 / 100, y + radius * 12 / 100), radius * 38 / 100 - inset);
    graphics_fill_circle(ctx, GPoint(x + radius * 2 / 100, y - radius * 12 / 100), radius / 2 - inset);
    graphics_fill_circle(ctx, GPoint(x + radius / 2, y + radius * 14 / 100), radius * 36 / 100 - inset);
  }
  graphics_context_set_fill_color(ctx, GColorBlack);
}

static void prv_draw_falling(const Canvas *canvas, int x, int y, int radius, bool snow) {
  prv_draw_cloud(canvas, x, y - radius / 4, radius * 85 / 100);
  graphics_context_set_stroke_width(canvas->ctx, radius > 16 ? 3 : 1);
  for (int i = -1; i <= 1; i++) {
    const int drop = x + i * radius * 2 / 5;
    const int top = y + radius * 45 / 100;
    if (snow) {
      const int size = radius > 16 ? 4 : 2;
      graphics_fill_rect(canvas->ctx, GRect(drop - size / 2, top + (i ? 0 : radius / 4), size, size), 0, GCornerNone);
    } else {
      graphics_draw_line(canvas->ctx, GPoint(drop, top), GPoint(drop - radius * 15 / 100, y + radius * 9 / 10));
    }
  }
  graphics_context_set_stroke_width(canvas->ctx, 1);
}

void icon_sky(const Canvas *canvas, Sky sky, int x, int y, int radius) {
  switch (sky) {
    case SkyClear:
      draw_sun(canvas->ctx, x, y, radius);
      break;
    case SkyCloud:
      prv_draw_cloud(canvas, x, y, radius);
      break;
    default:
      prv_draw_falling(canvas, x, y, radius, sky == SkySnow);
      break;
  }
}

void icon_candle(const Canvas *canvas, int x, int y) {
  GContext *ctx = canvas->ctx;
  graphics_fill_rect(ctx, GRect(x - 6, y - 44, 13, 45), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(x - 1, y - 50, 2, 6), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(x - 13, y, 27, 5), 0, GCornerNone);
  GPoint flame[] = {{x, y - 72}, {x + 7, y - 57}, {x + 4, y - 50}, {x - 4, y - 50}, {x - 7, y - 57}};
  GPath path = {.num_points = ARRAY_LENGTH(flame), .points = flame};
  gpath_draw_filled(ctx, &path);
}

void icon_footprint(const Canvas *canvas, int x, int y) {
  prv_fill_oval(canvas->ctx, x - 10, y - 22, x + 9, y + 4);
  prv_fill_oval(canvas->ctx, x - 8, y + 9, x + 6, y + 22);
}
