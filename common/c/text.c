#include "text.h"

#define ROOM GRect(0, 0, 260, 160)

TextFont text_font_load(uint32_t resource, int size) {
  return (TextFont){fonts_load_custom_font(resource_get_handle(resource)), size};
}

void text_font_unload(TextFont *font) {
  if (font->font) fonts_unload_custom_font(font->font);
  font->font = NULL;
}

// Hebrew letters and their punctuation all start with these bytes in UTF-8.
static bool prv_is_hebrew(const char *text) {
  for (; *text; text++) {
    if (*text == (char)0xD6 || *text == (char)0xD7) return true;
  }
  return false;
}

static int prv_measure(const char *text, GFont font) {
  return graphics_text_layout_get_content_size(text, font, ROOM, GTextOverflowModeWordWrap,
                                               GTextAlignmentLeft).w;
}

// Copies one character into `glyph` and returns its length in bytes.
static int prv_take_glyph(const char *text, char glyph[3]) {
  const int bytes = (*text & 0x80) ? 2 : 1;
  memcpy(glyph, text, bytes);
  glyph[bytes] = '\0';
  return bytes;
}

static int prv_glyph_width(const char *glyph, TextFont font) {
  // The firmware trims a lone space to nothing.
  return *glyph == ' ' ? (font.size * 7 + 15) / 30 : prv_measure(glyph, font.font);
}

int text_width(const char *text, TextFont font) {
  if (!prv_is_hebrew(text)) return prv_measure(text, font.font);
  int width = 0;
  char glyph[3];
  while (*text) {
    text += prv_take_glyph(text, glyph);
    width += prv_glyph_width(glyph, font);
  }
  return width;
}

static void prv_draw_run(GContext *ctx, const char *text, TextFont font, int left, int width, int baseline) {
  // The firmware puts the baseline one font size below the top of the box. The
  // extra room on both sides keeps wide glyphs from wrapping.
  graphics_draw_text(ctx, text, font.font, GRect(left - 4, baseline - font.size, width + 8, font.size * 2),
                     GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
}

void text_draw(GContext *ctx, const char *text, TextFont font, int x, int baseline, TextAlign align) {
  const int width = text_width(text, font);
  const int left = align == TextLeft ? x : (align == TextRight ? x - width : x - width / 2);
  if (!prv_is_hebrew(text)) {
    prv_draw_run(ctx, text, font, left, width, baseline);
    return;
  }
  int right = left + width;
  char glyph[3];
  while (*text) {
    text += prv_take_glyph(text, glyph);
    const int glyph_width = prv_glyph_width(glyph, font);
    right -= glyph_width;
    if (*glyph != ' ') prv_draw_run(ctx, glyph, font, right, glyph_width, baseline);
  }
}
