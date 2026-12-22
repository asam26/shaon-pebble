#include "screens.h"

#define TICKS 72
#define TICKS_BETWEEN_LONG 6
#define LABEL_RADIUS 97

static void prv_draw_calibrate(const Canvas *canvas) {
  graphics_context_set_stroke_width(canvas->ctx, 5);
  graphics_draw_circle(canvas->ctx, GPoint(CENTER - 33, 92), 32);
  graphics_draw_circle(canvas->ctx, GPoint(CENTER + 33, 92), 32);
  graphics_context_set_stroke_width(canvas->ctx, 1);
  canvas_text(canvas, 170, "סובב את היד", canvas->fonts->he28, "Turn your wrist", canvas->fonts->en_bold20);
  canvas_text(canvas, 196, "בצורת שמונה", canvas->fonts->he24, "in a figure eight", canvas->fonts->en17);
}

static void prv_draw_ring(const Canvas *canvas, int32_t north) {
  static const char *const HEBREW[] = {"צ", "מז", "ד", "מע"};
  static const char *const ENGLISH[] = {"N", "E", "S", "W"};
  for (int i = 0; i < TICKS; i++) {
    const bool long_tick = i % TICKS_BETWEEN_LONG == 0;
    const int32_t angle = north + i * TRIG_MAX_ANGLE / TICKS;
    graphics_context_set_stroke_width(canvas->ctx, long_tick ? 3 : 1);
    graphics_draw_line(canvas->ctx, draw_polar(angle, 125), draw_polar(angle, long_tick ? 111 : 117));
  }
  graphics_context_set_stroke_width(canvas->ctx, 1);
  for (int i = 0; i < 4; i++) {
    const GPoint at = draw_polar(north + i * TRIG_MAX_ANGLE / 4, LABEL_RADIUS);
    if (canvas->model->hebrew) {
      text_draw(canvas->ctx, HEBREW[i], canvas->fonts->he22, at.x, at.y + 7, TextCenter);
    } else {
      text_draw(canvas->ctx, ENGLISH[i], canvas->fonts->en_bold17, at.x, at.y + 6, TextCenter);
    }
  }
}

static void prv_draw_arrow(const Canvas *canvas, int32_t angle) {
  GPoint points[] = {{0, -66}, {36, -18}, {13, -18}, {13, 58}, {-13, 58}, {-13, -18}, {-36, -18}};
  GPath path = {.num_points = ARRAY_LENGTH(points), .points = points};
  gpath_rotate_to(&path, angle);
  gpath_move_to(&path, GPoint(CENTER, CENTER));
  gpath_draw_filled(canvas->ctx, &path);
}

void screen_mizrach(const Canvas *canvas, const CompassHeadingData *heading) {
  if (heading->compass_status == CompassStatusUnavailable) {
    canvas_text(canvas, 138, "אין מצפן", canvas->fonts->he28, "No compass", canvas->fonts->en_bold20);
    return;
  }
  if (!canvas->model->has_place) {
    canvas_waiting_for_phone(canvas, "למציאת ירושלים", "to find Jerusalem");
    return;
  }
  if (heading->compass_status == CompassStatusDataInvalid) {
    prv_draw_calibrate(canvas);
    return;
  }
  // The watch measures from magnetic north, which can be many degrees from true
  // north. Pebble's heading grows counterclockwise, so on the screen it is also
  // how far clockwise north lies from the top.
  const int32_t north = heading->magnetic_heading - canvas->model->declination + TRIG_MAX_ANGLE;
  prv_draw_ring(canvas, north % TRIG_MAX_ANGLE);
  prv_draw_arrow(canvas, (north + canvas->model->jerusalem) % TRIG_MAX_ANGLE);
}
