#include "screens.h"

#define OMER_DAYS 49
#define WEEK_DAYS 7
#define RING_INNER 104
#define RING_OUTER 126
#define DOT_RADIUS 115
// Half the width of a block, as a share of half its slot, in 256ths.
#define BLOCK_SHARE 196

typedef struct {
  const char *english;
  const char *hebrew;
  const char *quality;
  const char *hebrew_quality;
} Sefirah;

static const Sefirah SEFIROT[WEEK_DAYS] = {
    {"Chesed", "חסד", "Love", "אהבה"},          {"Gevurah", "גבורה", "Restraint", "גבול"},
    {"Tiferet", "תפארת", "Compassion", "חמלה"}, {"Netzach", "נצח", "Endurance", "התמדה"},
    {"Hod", "הוד", "Gratitude", "הודיה"},       {"Yesod", "יסוד", "Connection", "קשר"},
    {"Malchut", "מלכות", "Presence", "נוכחות"},
};
static const char *const WITHIN[WEEK_DAYS] = {"within love",      "within restraint",  "within compassion",
                                              "within endurance", "within gratitude", "within connection",
                                              "within presence"};

// A shade is a color with some of every four pixels in a second, deeper one. The
// screen's 64 colors are too few for seven clean shades of each sefirah.
typedef struct {
  uint32_t light;
  uint32_t deep;
  uint8_t deep_pixels;
} Shade;

static const Shade SHADES[OMER_DAYS] = {
    // Chesed: white to blue
    {0xFFFFFF, 0xFFFFFF, 0}, {0xFFFFFF, 0xAAFFFF, 2}, {0xAAFFFF, 0xAAFFFF, 0}, {0xAAFFFF, 0x55AAFF, 1},
    {0xAAFFFF, 0x55AAFF, 2}, {0xAAFFFF, 0x55AAFF, 3}, {0x55AAFF, 0x55AAFF, 0},
    // Gevurah: red
    {0xFFAAAA, 0xFFAAAA, 0}, {0xFFAAAA, 0xFF5555, 2}, {0xFF5555, 0xFF5555, 0}, {0xFF5555, 0xFF0000, 2},
    {0xFF0000, 0xFF0000, 0}, {0xFF0000, 0xAA0000, 2}, {0xAA0000, 0xAA0000, 0},
    // Tiferet: green
    {0xAAFFAA, 0xAAFFAA, 0}, {0xAAFFAA, 0x55FF55, 2}, {0x55FF55, 0x55FF55, 0}, {0x55FF55, 0x00AA00, 2},
    {0x00AA00, 0x00AA00, 0}, {0x00AA00, 0x005500, 2}, {0x005500, 0x005500, 0},
    // Netzach: yellow
    {0xFFFFAA, 0xFFFFAA, 0}, {0xFFFFAA, 0xFFFF00, 2}, {0xFFFF00, 0xFFFF00, 0}, {0xFFFF00, 0xAAAA00, 1},
    {0xFFFF00, 0xAAAA00, 2}, {0xFFFF00, 0xAAAA00, 3}, {0xAAAA00, 0xAAAA00, 0},
    // Hod: orange
    {0xFFFFFF, 0xFFAA55, 2}, {0xFFAA55, 0xFFAA55, 0}, {0xFFAA00, 0xFFAA00, 0}, {0xFFAA00, 0xFF5500, 2},
    {0xFF5500, 0xFF5500, 0}, {0xFF5500, 0xAA5500, 2}, {0xAA5500, 0xAA5500, 0},
    // Yesod: indigo
    {0xAAAAFF, 0xAAAAFF, 0}, {0xAAAAFF, 0x5555FF, 2}, {0x5555FF, 0x5555FF, 0}, {0x5555FF, 0x5500AA, 2},
    {0x5500AA, 0x5500AA, 0}, {0x5500AA, 0x000055, 2}, {0x000055, 0x000055, 0},
    // Malchut: gray to black
    {0xFFFFFF, 0xAAAAAA, 2}, {0xAAAAAA, 0xAAAAAA, 0}, {0xAAAAAA, 0x555555, 2}, {0x555555, 0x555555, 0},
    {0x555555, 0x000000, 2}, {0x555555, 0x000000, 3}, {0x000000, 0x000000, 0},
};

static GColor prv_shade_at(const Shade *shade, int x, int y) {
  static const uint8_t ORDER[2][2] = {{0, 2}, {3, 1}};
  return GColorFromHEX(ORDER[y & 1][x & 1] < shade->deep_pixels ? shade->deep : shade->light);
}

// The block that a point, measured from the center, falls in, or -1 between
// blocks and off the ring. Block 0 starts at the top.
static int prv_block_at(int dx, int dy, bool clockwise) {
  const int distance = dx * dx + dy * dy;
  if (distance < RING_INNER * RING_INNER || distance > RING_OUTER * RING_OUTER) return -1;
  // In 1/49 turns: the whole part is the block, the rest is the place in its slot.
  const int32_t place = atan2_lookup(clockwise ? dx : -dx, -dy) * OMER_DAYS;
  const int from_middle = abs((int)(place % TRIG_MAX_ANGLE) - TRIG_MAX_ANGLE / 2);
  return from_middle <= TRIG_MAX_ANGLE / 2 * BLOCK_SHARE / 256 ? place / TRIG_MAX_ANGLE : -1;
}

// Colors the ring one pixel at a time, straight into the screen's memory, since
// Pebble has no fill that mixes two colors.
static void prv_draw_blocks(const Canvas *canvas, int count) {
  GBitmap *screen = graphics_capture_frame_buffer(canvas->ctx);
  if (!screen) return;
  const bool clockwise = !canvas->model->hebrew;

  for (int dy = -RING_OUTER; dy <= RING_OUTER; dy++) {
    const int y = CENTER + dy;
    const GBitmapDataRowInfo row = gbitmap_get_data_row_info(screen, y);
    for (int dx = -RING_OUTER; dx <= RING_OUTER; dx++) {
      const int x = CENTER + dx;
      const int block = prv_block_at(dx, dy, clockwise);
      if (block < 0 || block >= count || x < row.min_x || x > row.max_x) continue;
      const bool edge = prv_block_at(dx - 1, dy, clockwise) != block || prv_block_at(dx + 1, dy, clockwise) != block ||
                        prv_block_at(dx, dy - 1, clockwise) != block || prv_block_at(dx, dy + 1, clockwise) != block;
      row.data[x] = (edge ? GColorBlack : prv_shade_at(&SHADES[block], x, y)).argb;
    }
  }
  graphics_release_frame_buffer(canvas->ctx, screen);
}

void screen_omer(const Canvas *canvas) {
  const int day = model_omer_day(canvas->model, canvas->now);
  if (day == 0) return;

  prv_draw_blocks(canvas, day);
  for (int i = day; i < OMER_DAYS; i++) {
    const int32_t angle = canvas_ring_angle(canvas, (2 * i + 1) * TRIG_MAX_ANGLE / (2 * OMER_DAYS));
    const GPoint dot = draw_polar(angle, DOT_RADIUS);
    graphics_fill_rect(canvas->ctx, GRect(dot.x - 1, dot.y - 1, 2, 2), 0, GCornerNone);
  }

  const Fonts *fonts = canvas->fonts;
  const Sefirah *week = &SEFIROT[(day - 1) / WEEK_DAYS];
  const Sefirah *today = &SEFIROT[(day - 1) % WEEK_DAYS];
  char numeral[8];
  char number[8];
  char text[64];
  hebrew_numeral(day, numeral, sizeof(numeral));
  snprintf(number, sizeof(number), "%d", day);
  canvas_text(canvas, 66, "לעומר", fonts->he24, "Omer, day", fonts->en15);
  canvas_text(canvas, 128, numeral, fonts->he70, number, fonts->en_bold62);
  if (canvas->model->hebrew) {
    snprintf(text, sizeof(text), "%s שב%s", today->hebrew, week->hebrew);
    text_draw(canvas->ctx, text, fonts->he28, CENTER, 164, TextCenter);
    snprintf(text, sizeof(text), "%s בתוך %s", today->hebrew_quality, week->hebrew_quality);
    text_draw(canvas->ctx, text, fonts->he20, CENTER, 190, TextCenter);
  } else {
    snprintf(text, sizeof(text), "%s in %s", today->english, week->english);
    text_draw(canvas->ctx, text, fonts->en_bold20, CENTER, 164, TextCenter);
    text_draw(canvas->ctx, today->quality, fonts->en15, CENTER, 190, TextCenter);
    text_draw(canvas->ctx, WITHIN[(day - 1) / WEEK_DAYS], fonts->en15, CENTER, 208, TextCenter);
  }
}
