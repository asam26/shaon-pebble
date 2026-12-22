#include "letters.h"
#include "screens.h"

#define RING_RADIUS 120
#define LETTER_ARC_HALF_SWEEP (TRIG_MAX_ANGLE * 115 / 6283)
#define PALEO_X 76
#define PALEO_Y 186

void screen_shiviti(const Canvas *canvas) {
  GContext *ctx = canvas->ctx;
  graphics_context_set_stroke_width(ctx, 3);
  graphics_draw_circle(ctx, GPoint(CENTER, CENTER), 124);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_circle(ctx, GPoint(CENTER, CENTER), 117);
  text_draw(ctx, "שויתי", canvas->fonts->he32, CENTER, 82, TextCenter);
  text_draw(ctx, "יהוה", canvas->fonts->he80, CENTER, 155, TextCenter);
  text_draw(ctx, "לנגדי תמיד", canvas->fonts->he32, CENTER, 200, TextCenter);
}

static void prv_draw_paleo(GContext *ctx, const uint32_t rows[PALEO_HEIGHT]) {
  for (int y = 0; y < PALEO_HEIGHT; y++) {
    for (int x = 0; x < PALEO_WIDTH; x++) {
      if (rows[y] >> x & 1) graphics_draw_pixel(ctx, GPoint(PALEO_X + x, PALEO_Y + y));
    }
  }
}

void screen_letter(const Canvas *canvas, int letter) {
  // The ring fills counterclockwise, like the text.
  for (int i = 0; i < LETTER_COUNT; i++) {
    const int width = i <= letter ? 7 : 2;
    const int outer = RING_RADIUS + width / 2;
    const int32_t middle = TRIG_MAX_ANGLE - (2 * i + 1) * TRIG_MAX_ANGLE / (2 * LETTER_COUNT);
    graphics_fill_radial(canvas->ctx, GRect(CENTER - outer, CENTER - outer, outer * 2 + 1, outer * 2 + 1),
                         GOvalScaleModeFitCircle, width, middle - LETTER_ARC_HALF_SWEEP,
                         middle + LETTER_ARC_HALF_SWEEP);
  }
  text_draw(canvas->ctx, LETTERS[letter], canvas->fonts->he_letter, CENTER, 142, TextCenter);
  draw_rule(canvas->ctx, 176, 29);
  prv_draw_paleo(canvas->ctx, PALEO_ROWS[letter]);
  text_draw(canvas->ctx, LETTER_NAMES[letter], canvas->fonts->he28, 188, 208, TextRight);
}

// The heading's own corners are what must stay on the screen.
static void prv_draw_parasha(const Canvas *canvas, const char *name) {
  const TextFont sizes[] = {canvas->fonts->en_bold20, canvas->fonts->en_bold17, canvas->fonts->en_bold15};
  size_t size = 0;
  while (size + 1 < ARRAY_LENGTH(sizes) && text_width(name, sizes[size]) > 2 * draw_half_width(24) - 8) size++;
  text_draw(canvas->ctx, name, sizes[size], CENTER, 38, TextCenter);
}

void screen_quote(const Canvas *canvas) {
  const Quote *quote = model_quote(canvas->model, canvas->now);
  if (!quote) {
    canvas_waiting_for_phone(canvas, "לפרשת השבוע", "for this week's parasha");
    return;
  }
  char source[40];
  if (canvas->model->hebrew) {
    char chapter[8];
    char verse[8];
    hebrew_marked_numeral(quote->chapter, chapter, sizeof(chapter));
    hebrew_marked_numeral(quote->verse, verse, sizeof(verse));
    snprintf(source, sizeof(source), "%s %s %s", BOOKS_HEBREW[quote->book], chapter, verse);
    text_draw(canvas->ctx, quote->hebrew_parasha, canvas->fonts->he28, CENTER, 38, TextCenter);
  } else {
    snprintf(source, sizeof(source), "%s %d:%d", BOOKS_ENGLISH[quote->book], quote->chapter, quote->verse);
    prv_draw_parasha(canvas, quote->parasha);
  }
  draw_rule(canvas->ctx, 48, 14);
  canvas_flow(canvas, 52, 212, quote->hebrew, quote->english);
  draw_rule(canvas->ctx, 216, 14);
  canvas_text(canvas, 236, source, canvas->fonts->he20, source, canvas->fonts->en_bold15);
}
