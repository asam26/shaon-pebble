#include "screens.h"

#define ICON_Y 22
#define TEXT_TOP 74
#define TEXT_BOTTOM 226
#define TEXT_BOTTOM_ABOVE_CARET 222
#define CARET_Y 235

static void prv_draw_moon(GContext *ctx, int x, int y, int radius) {
  for (int dy = -radius; dy <= radius; dy++) {
    for (int dx = -radius; dx <= radius; dx++) {
      if ((x + dx) % 3 == 0 && (y + dy) % 3 == 0 && dx * dx + dy * dy < radius * radius) {
        graphics_draw_pixel(ctx, GPoint(x + dx, y + dy));
      }
    }
  }
  graphics_context_set_stroke_width(ctx, 2);
  graphics_draw_circle(ctx, GPoint(x, y), radius);
  graphics_context_set_stroke_width(ctx, 1);
}

static void prv_draw_heading(const Canvas *canvas, bool night, const char *hebrew, const char *english) {
  if (night) {
    prv_draw_moon(canvas->ctx, CENTER, ICON_Y, 12);
  } else {
    draw_sun(canvas->ctx, CENTER, ICON_Y, 15);
  }
  canvas_text(canvas, 60, hebrew, canvas->fonts->he24, english, canvas->fonts->en_bold17);
  draw_rule(canvas->ctx, 68, 14);
}

static bool prv_is_night(const Canvas *canvas) {
  return model_period(canvas->model, canvas->now) == PeriodNight;
}

void screen_modeh_ani(const Canvas *canvas) {
  prv_draw_heading(canvas, false, "מודה אני", "Modeh Ani");
  canvas_flow(canvas, TEXT_TOP, TEXT_BOTTOM, "מודה אני לפניך מלך חי וקים שהחזרת בי נשמתי בחמלה, רבה אמונתך",
              "I give thanks before You, living and enduring King, for returning my soul to me with compassion. "
              "Great is Your faithfulness.");
}

void screen_shema(const Canvas *canvas) {
  const Fonts *fonts = canvas->fonts;
  prv_draw_heading(canvas, prv_is_night(canvas), "שמע", "Shema");
  if (canvas->model->hebrew) {
    static const char *const SHEMA[] = {"שמע ישראל", "יהוה אלהינו", "יהוה אחד"};
    for (int i = 0; i < 3; i++) text_draw(canvas->ctx, SHEMA[i], fonts->he36, CENTER, 102 + i * 36, TextCenter);
    text_draw(canvas->ctx, "ברוך שם כבוד מלכותו", fonts->he20, CENTER, 200, TextCenter);
    text_draw(canvas->ctx, "לעולם ועד", fonts->he20, CENTER, 220, TextCenter);
  } else {
    static const char *const SHEMA[] = {"Listen, Israel:", "YHWH is our God,", "YHWH is one."};
    static const char *const BLESSED[] = {"Blessed is the name of the", "glory of God's kingdom,", "forever and ever."};
    for (int i = 0; i < 3; i++) {
      text_draw(canvas->ctx, SHEMA[i], fonts->en_bold23, CENTER, 95 + i * 27, TextCenter);
      text_draw(canvas->ctx, BLESSED[i], fonts->en15, CENTER, 177 + i * 18, TextCenter);
    }
  }
  canvas_caret(canvas, CARET_Y, false);
}

// ---- V'ahavta, on three screens ----

static void prv_draw_vahavta(const Canvas *canvas, const char *hebrew, const char *english, bool last) {
  prv_draw_heading(canvas, prv_is_night(canvas), "ואהבת", "V'ahavta");
  canvas_flow(canvas, TEXT_TOP, last ? TEXT_BOTTOM : TEXT_BOTTOM_ABOVE_CARET, hebrew, english);
  if (!last) canvas_caret(canvas, CARET_Y, false);
}

void screen_vahavta_love(const Canvas *canvas) {
  prv_draw_vahavta(canvas,
                   "ואהבת את יהוה אלהיך בכל לבבך ובכל נפשך ובכל מאדך והיו הדברים האלה אשר אנכי מצוך היום על לבבך",
                   "Love YHWH your God with all your heart, with all your soul and with all your strength. "
                   "Let these words that I command you today be on your heart.",
                   false);
}

void screen_vahavta_teach(const Canvas *canvas) {
  prv_draw_vahavta(canvas, "ושננתם לבניך ודברת בם בשבתך בביתך ובלכתך בדרך ובשכבך ובקומך",
                   "Teach them to your children, and speak of them when you sit at home and when you walk on the road, "
                   "when you lie down and when you rise.",
                   false);
}

void screen_vahavta_bind(const Canvas *canvas) {
  prv_draw_vahavta(canvas, "וקשרתם לאות על ידך והיו לטטפת בין עיניך וכתבתם על מזזות ביתך ובשעריך",
                   "Bind them as a sign on your hand, and let them be a symbol between your eyes. "
                   "Write them on the doorposts of your house and on your gates.",
                   true);
}

// ---- The short prayer that opens with a prayer buzz, from Berakhot 29b ----

void screen_tefillah_ketzarah(const Canvas *canvas, Prayer prayer) {
  static const char *const HEBREW[PrayerCount] = {"שחרית", "מנחה", "מעריב"};
  static const char *const ENGLISH[PrayerCount] = {"Shacharit", "Mincha", "Maariv"};
  prv_draw_heading(canvas, prayer == Maariv, HEBREW[prayer], ENGLISH[prayer]);
  canvas_flow(canvas, TEXT_TOP, TEXT_BOTTOM,
              "צרכי עמך ישראל מרובין ודעתם קצרה, יהי רצון מלפניך יהוה אלהינו שתתן לכל אחד ואחד כדי פרנסתו "
              "ולכל גויה וגויה די מחסורה, ברוך אתה יהוה שומע תפלה",
              "Your people Israel need so much, and we hardly know how to ask. May it be Your will, YHWH our God, "
              "to give each of us what sustains us, and every body what it is missing. Blessed are You, YHWH, who "
              "hears prayer.");
}
