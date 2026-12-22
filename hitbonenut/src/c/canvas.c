#include "canvas.h"

#include "common/flow.h"

void fonts_load(Fonts *fonts) {
  *fonts = (Fonts){
      .he20 = text_font_load(RESOURCE_ID_FONT_HE_20, 20),
      .he22 = text_font_load(RESOURCE_ID_FONT_HE_22, 22),
      .he24 = text_font_load(RESOURCE_ID_FONT_HE_24, 24),
      .he28 = text_font_load(RESOURCE_ID_FONT_HE_28, 28),
      .he32 = text_font_load(RESOURCE_ID_FONT_HE_32, 32),
      .he36 = text_font_load(RESOURCE_ID_FONT_HE_36, 36),
      .he44 = text_font_load(RESOURCE_ID_FONT_HE_44, 44),
      .he80 = text_font_load(RESOURCE_ID_FONT_HE_80, 80),
      .he_letter = text_font_load(RESOURCE_ID_FONT_HE_LETTER_108, 108),
      .en15 = text_font_load(RESOURCE_ID_FONT_EN_15, 15),
      .en17 = text_font_load(RESOURCE_ID_FONT_EN_17, 17),
      .en19 = text_font_load(RESOURCE_ID_FONT_EN_19, 19),
      .en22 = text_font_load(RESOURCE_ID_FONT_EN_22, 22),
      .en_bold15 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_15, 15),
      .en_bold17 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_17, 17),
      .en_bold20 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_20, 20),
      .en_bold23 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_23, 23),
      .en_bold30 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_30, 30),
      .en_bold68 = text_font_load(RESOURCE_ID_FONT_EN_BOLD_68, 68),
  };
}

void fonts_unload(Fonts *fonts) {
  TextFont *const all[] = {
      &fonts->he20,      &fonts->he22,      &fonts->he24,      &fonts->he28,      &fonts->he32,
      &fonts->he36,      &fonts->he44,      &fonts->he80,      &fonts->he_letter, &fonts->en15,
      &fonts->en17,      &fonts->en19,      &fonts->en22,      &fonts->en_bold15, &fonts->en_bold17,
      &fonts->en_bold20, &fonts->en_bold23, &fonts->en_bold30, &fonts->en_bold68};
  for (size_t i = 0; i < ARRAY_LENGTH(all); i++) text_font_unload(all[i]);
}

void canvas_text(const Canvas *canvas, int baseline, const char *hebrew, TextFont hebrew_font,
                 const char *english, TextFont english_font) {
  if (canvas->model->hebrew) {
    text_draw(canvas->ctx, hebrew, hebrew_font, CENTER, baseline, TextCenter);
  } else {
    text_draw(canvas->ctx, english, english_font, CENTER, baseline, TextCenter);
  }
}

void canvas_flow(const Canvas *canvas, int top, int bottom, const char *hebrew, const char *english) {
  const Fonts *fonts = canvas->fonts;
  if (canvas->model->hebrew) {
    const TextFont sizes[] = {fonts->he32, fonts->he28, fonts->he24, fonts->he22, fonts->he20};
    flow_draw(canvas->ctx, top, bottom, hebrew, true, sizes, ARRAY_LENGTH(sizes));
  } else {
    const TextFont sizes[] = {fonts->en22, fonts->en19, fonts->en17, fonts->en15};
    flow_draw(canvas->ctx, top, bottom, english, false, sizes, ARRAY_LENGTH(sizes));
  }
}

// ---- Small pieces ----

void canvas_waiting_for_phone(const Canvas *canvas, const char *hebrew_reason, const char *english_reason) {
  canvas_text(canvas, 128, "ממתין לטלפון", canvas->fonts->he28, "Waiting for your phone", canvas->fonts->en_bold20);
  canvas_text(canvas, 156, hebrew_reason, canvas->fonts->he24, english_reason, canvas->fonts->en15);
}

void canvas_caret(const Canvas *canvas, int y, bool up) {
  for (int row = 0; row <= 8; row++) {
    graphics_fill_rect(canvas->ctx, GRect(CENTER - 8 + row, up ? y - row : y + row, 17 - 2 * row, 1), 0, GCornerNone);
  }
}
