#include "draw.h"

void draw_clear(GContext *ctx, const Layer *layer) {
  graphics_context_set_antialiased(ctx, false);
  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
  graphics_context_set_fill_color(ctx, GColorBlack);
  graphics_context_set_stroke_color(ctx, GColorBlack);
  graphics_context_set_text_color(ctx, GColorBlack);
}

int draw_half_width(int y) {
  int half = 0;
  while ((half + 1) * (half + 1) + (y - CENTER) * (y - CENTER) <= CENTER * CENTER) half++;
  return half;
}

void draw_rule(GContext *ctx, int y, int inset) {
  const int half = draw_half_width(y) - inset;
  graphics_fill_rect(ctx, GRect(CENTER - half, y, half * 2 + 1, 1), 0, GCornerNone);
}

static int prv_round_ratio(int32_t value) {
  return (value + (value >= 0 ? TRIG_MAX_RATIO / 2 : -TRIG_MAX_RATIO / 2)) / TRIG_MAX_RATIO;
}

GPoint draw_polar(int32_t angle, int radius) {
  return GPoint(CENTER + prv_round_ratio(sin_lookup(angle) * radius),
                CENTER - prv_round_ratio(cos_lookup(angle) * radius));
}

void draw_sun(GContext *ctx, int x, int y, int radius) {
  const int core = radius * 11 / 20;
  const int width = radius > 16 ? 3 : 1;
  for (int dy = -core; dy <= core; dy++) {
    for (int dx = -core; dx <= core; dx++) {
      if ((x + dx) % 3 == 0 && (y + dy) % 3 == 0 && dx * dx + dy * dy <= core * core) {
        graphics_draw_pixel(ctx, GPoint(x + dx, y + dy));
      }
    }
  }
  graphics_context_set_stroke_width(ctx, width);
  graphics_draw_circle(ctx, GPoint(x, y), core);
  for (int i = 0; i < 12; i++) {
    const int32_t angle = i * TRIG_MAX_ANGLE / 12;
    const int32_t sine = sin_lookup(angle);
    const int32_t cosine = cos_lookup(angle);
    const int inner = radius * 3 / 4;
    graphics_draw_line(ctx, GPoint(x + sine * inner / TRIG_MAX_RATIO, y - cosine * inner / TRIG_MAX_RATIO),
                       GPoint(x + sine * radius / TRIG_MAX_RATIO, y - cosine * radius / TRIG_MAX_RATIO));
  }
  graphics_context_set_stroke_width(ctx, 1);
}
