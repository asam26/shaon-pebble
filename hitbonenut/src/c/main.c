#include <pebble.h>

#include "buzzes.h"
#include "common/update.h"
#include "letters.h"
#include "screens.h"

#define INBOX_SIZE 320
#define OUTBOX_SIZE 64
#define COMPASS_HOLD_MS 700
#define SWIPE_PIXELS 40
// After Shaon, which starts on the hour.
#define NIGHT_MINUTE 5
// The prayer closes itself when nobody comes to it.
#define PRAYER_SHOWN_MS (5 * 60 * 1000)
#define FRAME_MS 100
// A forgotten visualizer stops moving, to save the battery. Any button wakes it.
#define VISUAL_MOVES_MS (10 * 60 * 1000)
// The still picture on the visualizer's page.
#define STILL_MS 1000
#define FIRST_MINUTES 1

static const uint8_t MINUTES[] = {10, 20, 30, 40, 60};

// The parts of a nightly update.
enum { PartTimes = 1, PartEvents = 2, AllParts = 3 };

// Where a page leads when Select opens it.
typedef enum { InPages, InLetters, InVisualizer, InMinutes, InSitting, InGently } Place;

typedef struct {
  void (*draw)(const Canvas *canvas);
  Place opens;
  bool hidden_on_shabbat;
} Page;

static void prv_draw_letters_page(const Canvas *canvas);
static void prv_draw_visualizer_page(const Canvas *canvas);
static void prv_draw_mizrach_page(const Canvas *canvas);

static const Page PAGES[] = {
    {.draw = screen_modeh_ani},
    {.draw = screen_shema},
    {.draw = screen_vahavta_love},
    {.draw = screen_vahavta_teach},
    {.draw = screen_vahavta_bind},
    {.draw = screen_shiviti},
    {.draw = prv_draw_letters_page, .opens = InLetters},
    {.draw = prv_draw_visualizer_page, .opens = InVisualizer},
    {.draw = screen_hitbodedut, .opens = InMinutes, .hidden_on_shabbat = true},
    {.draw = screen_quote},
    {.draw = prv_draw_mizrach_page},
};
#define PAGE_COUNT ((int)ARRAY_LENGTH(PAGES))

static Window *s_window;
static Layer *s_layer;
static Window *s_prayer_window;
static Layer *s_prayer_layer;
static AppTimer *s_prayer_timer;
static BuzzedPrayer s_prayer;
static Model s_model;
static Fonts s_fonts;
static GPoint s_touch_start;

static Place s_place;
static int s_page;
static int s_letter;
static int s_visual;
static uint32_t s_visual_ms;
static uint32_t s_visual_stops_ms;
static int s_minutes = FIRST_MINUTES;
static AppTimer *s_place_timer;  // the next frame, or the end of hitbodedut
static bool s_compass_on;
// A prayer whose buzz came during hitbodedut waits for it to end.
static bool s_prayer_waits;

// ---- Drawing ----

static Canvas prv_canvas(Layer *layer, GContext *ctx) {
  draw_clear(ctx, layer);
  return (Canvas){.ctx = ctx, .model = &s_model, .fonts = &s_fonts, .now = time(NULL)};
}

static void prv_draw_letters_page(const Canvas *canvas) { screen_letter(canvas, s_letter); }

static void prv_draw_visualizer_page(const Canvas *canvas) { screen_visual(canvas, s_visual, STILL_MS); }

static void prv_draw_mizrach_page(const Canvas *canvas) {
  CompassHeadingData heading;
  compass_service_peek(&heading);
  screen_mizrach(canvas, &heading);
}

static void prv_update_layer(Layer *layer, GContext *ctx) {
  const Canvas canvas = prv_canvas(layer, ctx);
  switch (s_place) {
    case InPages:
      PAGES[s_page].draw(&canvas);
      break;
    case InLetters:
      prv_draw_letters_page(&canvas);
      break;
    case InVisualizer:
      screen_visual(&canvas, s_visual, s_visual_ms);
      break;
    case InMinutes:
      screen_minutes(&canvas, MINUTES[s_minutes]);
      break;
    case InSitting:
      screen_trees(&canvas);
      break;
    case InGently:
      screen_gently(&canvas);
      break;
  }
}

static void prv_update_prayer(Layer *layer, GContext *ctx) {
  const Canvas canvas = prv_canvas(layer, ctx);
  screen_tefillah_ketzarah(&canvas, s_prayer.prayer);
}

// ---- Moving around ----

static void prv_show_prayer(BuzzedPrayer prayer);

static void prv_heading_changed(CompassHeadingData heading) { layer_mark_dirty(s_layer); }

// The compass runs only while its page is in view.
static void prv_update_compass(void) {
  const bool wanted = s_place == InPages && PAGES[s_page].draw == prv_draw_mizrach_page;
  if (wanted == s_compass_on) return;
  s_compass_on = wanted;
  if (wanted) {
    compass_service_set_heading_filter(TRIG_MAX_ANGLE / 180);
    compass_service_subscribe(prv_heading_changed);
  } else {
    compass_service_unsubscribe();
  }
}

static void prv_next_frame(void *context) {
  s_visual_ms += FRAME_MS;
  s_place_timer = s_visual_ms < s_visual_stops_ms ? app_timer_register(FRAME_MS, prv_next_frame, NULL) : NULL;
  layer_mark_dirty(s_layer);
}

static void prv_move_visual(void) {
  s_visual_stops_ms = s_visual_ms + VISUAL_MOVES_MS;
  if (!s_place_timer) s_place_timer = app_timer_register(FRAME_MS, prv_next_frame, NULL);
}

static void prv_go(Place place);

static void prv_sitting_over(void *context) {
  s_place_timer = NULL;
  static const uint32_t SOFT[] = {200};
  vibes_enqueue_custom_pattern((VibePattern){.durations = SOFT, .num_segments = 1});
  prv_go(InGently);
}

static void prv_go(Place place) {
  if (s_place_timer) app_timer_cancel(s_place_timer);
  s_place_timer = NULL;
  s_place = place;
  if (place == InVisualizer) {
    s_visual_ms = STILL_MS;
    prv_move_visual();
  } else if (place == InSitting) {
    s_place_timer = app_timer_register(MINUTES[s_minutes] * 60 * 1000, prv_sitting_over, NULL);
  } else if (place == InPages && s_prayer_waits) {
    s_prayer_waits = false;
    prv_show_prayer(s_prayer);
  }
  prv_update_compass();
  layer_mark_dirty(s_layer);
}

static bool prv_shabbat_mode(void) { return times_shabbat_mode(&s_model.times, time(NULL)); }

static void prv_step_page(int step) {
  do {
    s_page = (s_page + step + PAGE_COUNT) % PAGE_COUNT;
  } while (PAGES[s_page].hidden_on_shabbat && prv_shabbat_mode());
  prv_update_compass();
}

// Up is -1 and Down is 1.
static void prv_step(int step) {
  switch (s_place) {
    case InPages:
      prv_step_page(step);
      break;
    case InLetters:
      s_letter = (s_letter + step + LETTER_COUNT) % LETTER_COUNT;
      break;
    case InVisualizer:
      s_visual = (s_visual + step + VISUAL_COUNT) % VISUAL_COUNT;
      s_visual_ms = 0;
      prv_move_visual();
      break;
    case InMinutes: {
      const int next = s_minutes - step;
      if (next >= 0 && next < (int)ARRAY_LENGTH(MINUTES)) s_minutes = next;
      break;
    }
    case InSitting:
      break;
    case InGently:
      prv_go(InPages);
      break;
  }
  layer_mark_dirty(s_layer);
}

static int prv_first_page(void) {
  static void (*const FIRST[])(const Canvas *) = {
      [PeriodMorning] = screen_modeh_ani, [PeriodDay] = screen_shiviti, [PeriodNight] = screen_shema};
  int page = 0;
  while (PAGES[page].draw != FIRST[model_period(&s_model, time(NULL))]) page++;
  return page;
}

static void prv_minute_passed(struct tm *now, TimeUnits changed) {
  if (PAGES[s_page].hidden_on_shabbat && prv_shabbat_mode()) {
    s_page = prv_first_page();
    if (s_place == InMinutes || s_place == InSitting) prv_go(InPages);
    layer_mark_dirty(s_layer);
  }
}

// ---- Buttons and touch ----

static void prv_up_clicked(ClickRecognizerRef recognizer, void *context) { prv_step(-1); }

static void prv_down_clicked(ClickRecognizerRef recognizer, void *context) { prv_step(1); }

static void prv_select_clicked(ClickRecognizerRef recognizer, void *context) {
  switch (s_place) {
    case InPages:
      if (PAGES[s_page].opens != InPages) {
        prv_go(PAGES[s_page].opens);
      } else {
        model_set_hebrew(&s_model, !s_model.hebrew);
      }
      break;
    case InMinutes:
      prv_go(InSitting);
      break;
    case InGently:
      prv_go(InPages);
      break;
    default:
      break;
  }
  layer_mark_dirty(s_layer);
}

static void prv_select_held(ClickRecognizerRef recognizer, void *context) {
  if (s_place != InPages) return;
  while (PAGES[s_page].draw != prv_draw_mizrach_page) s_page = (s_page + 1) % PAGE_COUNT;
  prv_go(InPages);
}

static void prv_back_clicked(ClickRecognizerRef recognizer, void *context) {
  if (s_place == InPages) {
    window_stack_pop(true);
  } else {
    prv_go(InPages);
  }
}

static void prv_configure_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_UP, prv_up_clicked);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_down_clicked);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_clicked);
  window_long_click_subscribe(BUTTON_ID_SELECT, COMPASS_HOLD_MS, prv_select_held, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, prv_back_clicked);
}

// Swiping up or left goes on, and down or right goes back, as on a phone.
static void prv_touched(const TouchEvent *event, void *context) {
  if (event->type == TouchEvent_Touchdown) s_touch_start = GPoint(event->x, event->y);
  if (event->type != TouchEvent_Liftoff || event->non_navigational) return;
  if (prv_shabbat_mode() || window_stack_get_top_window() != s_window) return;
  const int dx = event->x - s_touch_start.x;
  const int dy = event->y - s_touch_start.y;
  const int along = abs(dx) > abs(dy) ? dx : dy;
  if (abs(along) >= SWIPE_PIXELS) prv_step(along < 0 ? 1 : -1);
}

// ---- Prayer buzzes ----

static void prv_prayer_timed_out(void *context) {
  s_prayer_timer = NULL;
  window_stack_remove(s_prayer_window, true);
}

static void prv_keep_prayer_open(void) {
  if (s_prayer_timer) app_timer_cancel(s_prayer_timer);
  s_prayer_timer = app_timer_register(PRAYER_SHOWN_MS, prv_prayer_timed_out, NULL);
}

static void prv_prayer_select_clicked(ClickRecognizerRef recognizer, void *context) {
  model_set_hebrew(&s_model, !s_model.hebrew);
  prv_keep_prayer_open();
  layer_mark_dirty(s_prayer_layer);
}

static void prv_configure_prayer_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_prayer_select_clicked);
}

static void prv_prayer_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_prayer_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_prayer_layer, prv_update_prayer);
  layer_add_child(root, s_prayer_layer);
}

static void prv_prayer_unload(Window *window) {
  layer_destroy(s_prayer_layer);
  s_prayer_layer = NULL;
  if (s_prayer_timer) app_timer_cancel(s_prayer_timer);
  s_prayer_timer = NULL;
}

static void prv_show_prayer(BuzzedPrayer prayer) {
  if (!buzz_is_timely(&s_model, prayer, time(NULL))) return;
  s_prayer = prayer;
  if (s_place == InSitting || s_place == InGently) {
    s_prayer_waits = true;
    return;
  }
  model_mark_buzzed(&s_model, prayer.prayer, prayer.civil_day);
  buzz_vibrate();
  light_enable_interaction();
  prv_keep_prayer_open();
  if (window_stack_contains_window(s_prayer_window)) {
    layer_mark_dirty(s_prayer_layer);
  } else {
    window_stack_push(s_prayer_window, true);
  }
}

// ---- Phone ----

static void prv_schedule(void) {
  const time_t now = time(NULL);
  buzzes_schedule(&s_model, now);
  update_schedule_night(&s_model.times, s_model.night_hour, NIGHT_MINUTE, now);
}

// The phone is asked only at night, or when something is missing.
static void prv_ask_phone(void) {
  if (!update_running() && !model_needs_update(&s_model, time(NULL))) return;
  DictionaryIterator *message;
  if (app_message_outbox_begin(&message) != APP_MSG_OK) return;
  dict_write_uint8(message, MESSAGE_KEY_NeedData, 1);
  app_message_outbox_send();
}

static void prv_update(UpdateDone done) {
  update_begin(AllParts, done);
  prv_ask_phone();
}

// After the update that opened the app.
static void prv_close(bool complete) { window_stack_pop_all(false); }

static void prv_woke_up(WakeupId id, int32_t cookie) {
  if (cookie == NIGHT_COOKIE) {
    prv_update(NULL);
  } else {
    prv_show_prayer(buzz_from_cookie(cookie));
  }
  prv_schedule();
}

static const Tuple *prv_find_bytes(DictionaryIterator *message, uint32_t key) {
  const Tuple *tuple = dict_find(message, key);
  return tuple && tuple->type == TUPLE_BYTE_ARRAY ? tuple : NULL;
}

static void prv_message_received(DictionaryIterator *message, void *context) {
  const Tuple *tuple;
  uint8_t parts = 0;
  if (dict_find(message, MESSAGE_KEY_Ready)) prv_ask_phone();
  if ((tuple = prv_find_bytes(message, MESSAGE_KEY_Zmanim))) {
    model_set_zmanim(&s_model, tuple->value->data, tuple->length);
    parts |= PartTimes;
  }
  if ((tuple = prv_find_bytes(message, MESSAGE_KEY_Quiet))) {
    model_set_quiet(&s_model, tuple->value->data, tuple->length);
    parts |= PartEvents;
  }
  if ((tuple = prv_find_bytes(message, MESSAGE_KEY_Parashot))) {
    model_set_parashot(&s_model, tuple->value->data, tuple->length);
  }
  if ((tuple = prv_find_bytes(message, MESSAGE_KEY_Mizrach))) {
    model_set_mizrach(&s_model, tuple->value->data, tuple->length);
  }
  if ((tuple = dict_find(message, MESSAGE_KEY_Israel))) model_set_israel(&s_model, tuple->value->uint8 != 0);
  if ((tuple = dict_find(message, MESSAGE_KEY_NightHour))) model_set_night_hour(&s_model, tuple->value->int32);
  prv_schedule();
  if (s_layer) layer_mark_dirty(s_layer);
  update_received(parts);
}

static void prv_message_dropped(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_WARNING, "Message dropped: %d", (int)reason);
}

// ---- Life cycle ----

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, prv_update_layer);
  layer_add_child(root, s_layer);
  touch_service_subscribe(prv_touched, NULL);
  tick_timer_service_subscribe(MINUTE_UNIT, prv_minute_passed);
  s_page = prv_first_page();
}

static void prv_window_unload(Window *window) {
  if (s_place_timer) app_timer_cancel(s_place_timer);
  if (s_compass_on) compass_service_unsubscribe();
  tick_timer_service_unsubscribe();
  touch_service_unsubscribe();
  layer_destroy(s_layer);
  s_layer = NULL;
}

static void prv_init(void) {
  model_load(&s_model);
  fonts_load(&s_fonts);
  s_window = window_create();
  window_set_click_config_provider(s_window, prv_configure_clicks);
  window_set_window_handlers(s_window, (WindowHandlers){.load = prv_window_load, .unload = prv_window_unload});
  s_prayer_window = window_create();
  window_set_click_config_provider(s_prayer_window, prv_configure_prayer_clicks);
  window_set_window_handlers(s_prayer_window,
                             (WindowHandlers){.load = prv_prayer_load, .unload = prv_prayer_unload});

  app_message_register_inbox_received(prv_message_received);
  app_message_register_inbox_dropped(prv_message_dropped);
  app_message_open(INBOX_SIZE, OUTBOX_SIZE);
  wakeup_service_subscribe(prv_woke_up);

  WakeupId id;
  int32_t cookie = 0;
  if (launch_reason() == APP_LAUNCH_WAKEUP && wakeup_get_launch_event(&id, &cookie) && cookie == NIGHT_COOKIE) {
    prv_schedule();
    if (!connection_service_peek_pebble_app_connection()) return;
    update_begin(AllParts, prv_close);
    window_stack_push(s_window, false);
    return;
  }
  if (launch_reason() == APP_LAUNCH_WAKEUP) {
    // Only the prayer opens, so closing it returns to the watchface.
    prv_show_prayer(buzz_from_cookie(cookie));
  } else {
    window_stack_push(s_window, true);
  }
  prv_schedule();
}

static void prv_deinit(void) {
  app_message_deregister_callbacks();
  window_destroy(s_prayer_window);
  window_destroy(s_window);
  fonts_unload(&s_fonts);
}

int main(void) {
  prv_init();
  // A buzz that comes too late opens nothing, nor does a nightly update without
  // the phone. Then there is nothing to run.
  if (window_stack_get_top_window()) app_event_loop();
  prv_deinit();
}
