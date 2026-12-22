#include "screens.h"

typedef struct {
  int16_t x;
  int16_t height;
} Tree;

static const Tree GROVE[] = {{-60, 46}, {-34, 70}, {2, 96}, {36, 62}, {62, 42}};

// Three stacked branches on a trunk. `scale` is in hundredths.
static void prv_draw_trees(const Canvas *canvas, int ground, int scale) {
  GContext *ctx = canvas->ctx;
  graphics_fill_rect(ctx, GRect(CENTER - 86 * scale / 100, ground, 172 * scale / 100 + 1, 2), 0, GCornerNone);
  for (size_t i = 0; i < ARRAY_LENGTH(GROVE); i++) {
    const int x = CENTER + GROVE[i].x * scale / 100;
    const int height = GROVE[i].height * scale / 100;
    graphics_fill_rect(ctx, GRect(x - 1, ground - height * 3 / 10, 3, height * 3 / 10), 0, GCornerNone);
    for (int branch = 0; branch < 3; branch++) {
      const int base = ground - height * (20 + 23 * branch) / 100;
      const int half = height * 27 * (100 - 24 * branch) / 10000;
      GPoint points[] = {{x - half, base}, {x + half, base}, {x, base - height * 36 / 100}};
      GPath path = {.num_points = ARRAY_LENGTH(points), .points = points};
      gpath_draw_filled(ctx, &path);
    }
  }
}

void screen_hitbodedut(const Canvas *canvas) {
  prv_draw_trees(canvas, 122, 80);
  canvas_text(canvas, 162, "התבודדות", canvas->fonts->he36, "Hitbodedut", canvas->fonts->en_bold23);
  canvas_text(canvas, 190, "לחיצה לבחירת זמן", canvas->fonts->he20, "Select to choose a time", canvas->fonts->en15);
}

void screen_minutes(const Canvas *canvas, int minutes) {
  const Fonts *fonts = canvas->fonts;
  char hebrew[8];
  char english[8];
  hebrew_numeral(minutes, hebrew, sizeof(hebrew));
  snprintf(english, sizeof(english), "%d", minutes);
  canvas_text(canvas, 46, "התבודדות", fonts->he24, "Hitbodedut", fonts->en17);
  canvas_caret(canvas, 74, true);
  canvas_text(canvas, 144, hebrew, fonts->he80, english, fonts->en_bold68);
  canvas_text(canvas, 174, "דקות", fonts->he24, "minutes", fonts->en_bold17);
  canvas_caret(canvas, 188, false);
  canvas_text(canvas, 224, "לחיצה להתחלה", fonts->he20, "Select to begin", fonts->en15);
}

void screen_trees(const Canvas *canvas) { prv_draw_trees(canvas, 178, 115); }

void screen_gently(const Canvas *canvas) {
  prv_draw_trees(canvas, 120, 80);
  canvas_text(canvas, 168, "בנחת", canvas->fonts->he44, "Gently", canvas->fonts->en_bold30);
  canvas_text(canvas, 198, "הזמן תם", canvas->fonts->he22, "Time is up", canvas->fonts->en17);
}
