#include <pebble.h>

#include "common/update.h"
#include "reminders.h"
#include "screens.h"

#define INBOX_SIZE 320
#define OUTBOX_SIZE 64
#define RESET_HOLD_MS 700
#define SWIPE_PIXELS 40
#define NIGHT_MINUTE 0
// A reminder closes itself, so it never stays up into Shabbat.
#define REMINDER_SHOWN_MS (60 * 1000)

// The parts of a nightly update.
enum { PartZmanim = 1, PartQuiet = 2, PartWeather = 4, AllParts = 7 };

typedef struct {
  void (*draw)(const Canvas *canvas);
  bool hidden_on_shabbat;
  bool omer_only;
} Page;

static const Page PAGES[] = {
    {.draw = screen_zmanim},
    {.draw = screen_calendar},
    {.draw = screen_omer, .omer_only = true},
    {.draw = screen_moon},
    {.draw = screen_month},
    {.draw = screen_weather},
    {.draw = screen_steps, .hidden_on_shabbat = true},
    {.draw = screen_stopwatch, .hidden_on_shabbat = true},
    {.draw = screen_utilities, .hidden_on_shabbat = true},
};
#define PAGE_COUNT ((int)ARRAY_LENGTH(PAGES))

static Window *s_window;
static Layer *s_layer;
static Window *s_reminder_window;
static Layer *s_reminder_layer;
static AppTimer *s_reminder_timer;
static Reminder s_reminder;
static Model s_model;
static Fonts s_fonts;
static int s_page;
static GPoint s_touch_start;
static uint8_t s_received;  // parts since the last complete update

// ---- Drawing ----

static Canvas prv_canvas(Layer *layer, GContext *ctx) {
  draw_clear(ctx, layer);
  return (Canvas){.ctx = ctx, .model = &s_model, .fonts = &s_fonts, .now = time(NULL)};
}

static void prv_update_page(Layer *layer, GContext *ctx) {
  const Canvas canvas = prv_canvas(layer, ctx);
  PAGES[s_page].draw(&canvas);
}

static void prv_update_reminder(Layer *layer, GContext *ctx) {
  const Canvas canvas = prv_canvas(layer, ctx);
  screen_candles(&canvas, s_reminder.minutes, s_reminder.candles);
}

// ---- Pages ----

static bool prv_page_available(int page) {
  const time_t now = time(NULL);
  if (PAGES[page].hidden_on_shabbat && times_shabbat_mode(&s_model.times, now)) return false;
  return !PAGES[page].omer_only || model_omer_day(&s_model, now) > 0;
}

static void prv_tick(struct tm *now, TimeUnits changed);

// Only a running stopwatch in view needs to redraw every second.
static void prv_update_ticking(void) {
  const bool every_second = PAGES[s_page].draw == screen_stopwatch && s_model.stopwatch.running;
  tick_timer_service_subscribe(every_second ? SECOND_UNIT : MINUTE_UNIT, prv_tick);
}

static void prv_show_page(int page) {
  s_page = page;
  prv_update_ticking();
  layer_mark_dirty(s_layer);
}

static void prv_step_page(int step) {
  int page = s_page;
  do {
    page = (page + step + PAGE_COUNT) % PAGE_COUNT;
  } while (!prv_page_available(page));
  prv_show_page(page);
}

static void prv_tick(struct tm *now, TimeUnits changed) {
  if (!prv_page_available(s_page)) prv_show_page(0);
  layer_mark_dirty(s_layer);
}

// ---- Buttons and touch ----

static void prv_up_clicked(ClickRecognizerRef recognizer, void *context) { prv_step_page(-1); }

static void prv_down_clicked(ClickRecognizerRef recognizer, void *context) { prv_step_page(1); }

static void prv_update_now(void);

static void prv_select_clicked(ClickRecognizerRef recognizer, void *context) {
  if (PAGES[s_page].draw == screen_utilities) {
    prv_update_now();
  } else if (PAGES[s_page].draw != screen_stopwatch) {
    model_set_hebrew(&s_model, !s_model.hebrew);
  } else {
    Stopwatch *stopwatch = &s_model.stopwatch;
    const int64_t now = stopwatch_now_ms();
    const int64_t elapsed = stopwatch_elapsed(stopwatch, now);
    *stopwatch = stopwatch->running ? (Stopwatch){.stopped_ms = elapsed}
                                    : (Stopwatch){.running = true, .started_ms = now - elapsed};
    model_save_stopwatch(&s_model);
    prv_update_ticking();
  }
  layer_mark_dirty(s_layer);
}

static void prv_select_held(ClickRecognizerRef recognizer, void *context) {
  if (PAGES[s_page].draw != screen_stopwatch) return;
  s_model.stopwatch = (Stopwatch){.running = false};
  model_save_stopwatch(&s_model);
  prv_update_ticking();
  layer_mark_dirty(s_layer);
}

static void prv_configure_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_UP, prv_up_clicked);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_down_clicked);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_clicked);
  window_long_click_subscribe(BUTTON_ID_SELECT, RESET_HOLD_MS, prv_select_held, NULL);
}

// Swiping up or left goes on, and down or right goes back, as on a phone.
static void prv_touched(const TouchEvent *event, void *context) {
  if (event->type == TouchEvent_Touchdown) s_touch_start = GPoint(event->x, event->y);
  if (event->type != TouchEvent_Liftoff || event->non_navigational) return;
  if (times_shabbat_mode(&s_model.times, time(NULL)) || window_stack_get_top_window() != s_window) return;
  const int dx = event->x - s_touch_start.x;
  const int dy = event->y - s_touch_start.y;
  const int along = abs(dx) > abs(dy) ? dx : dy;
  if (abs(along) >= SWIPE_PIXELS) prv_step_page(along < 0 ? 1 : -1);
}

// ---- Candle lighting reminder ----

static void prv_reminder_timed_out(void *context) {
  s_reminder_timer = NULL;
  window_stack_remove(s_reminder_window, true);
}

static void prv_reminder_dismissed(ClickRecognizerRef recognizer, void *context) {
  window_stack_remove(s_reminder_window, true);
}

static void prv_configure_reminder_clicks(void *context) {
  window_single_click_subscribe(BUTTON_ID_UP, prv_reminder_dismissed);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_reminder_dismissed);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_reminder_dismissed);
}

static void prv_reminder_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_reminder_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_reminder_layer, prv_update_reminder);
  layer_add_child(root, s_reminder_layer);
}

static void prv_reminder_unload(Window *window) {
  layer_destroy(s_reminder_layer);
  s_reminder_layer = NULL;
  if (s_reminder_timer) app_timer_cancel(s_reminder_timer);
  s_reminder_timer = NULL;
}

static void prv_show_reminder(int32_t cookie) {
  s_reminder = reminder_from_cookie(cookie);
  const time_t now = time(NULL);
  if (now >= s_reminder.candles || times_shabbat_mode(&s_model.times, now)) return;
  reminder_vibrate(&s_reminder);
  light_enable_interaction();
  if (s_reminder_timer) app_timer_cancel(s_reminder_timer);
  s_reminder_timer = app_timer_register(REMINDER_SHOWN_MS, prv_reminder_timed_out, NULL);
  if (window_stack_contains_window(s_reminder_window)) {
    layer_mark_dirty(s_reminder_layer);
  } else {
    window_stack_push(s_reminder_window, true);
  }
}

// ---- Phone ----

static void prv_schedule(void) {
  const time_t now = time(NULL);
  reminders_schedule(&s_model, now);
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
  s_received = 0;
  update_begin(AllParts, done);
  prv_ask_phone();
}

static void prv_redraw(bool complete) {
  if (s_layer) layer_mark_dirty(s_layer);
}

static void prv_update_now(void) {
  if (connection_service_peek_pebble_app_connection() && !update_running()) prv_update(prv_redraw);
}

// The utilities page shows the connection.
static void prv_connection_changed(bool connected) { prv_redraw(false); }

// After the update that opened the app.
static void prv_close(bool complete) { window_stack_pop_all(false); }

static void prv_woke_up(WakeupId id, int32_t cookie) {
  if (cookie == NIGHT_COOKIE) {
    prv_update(NULL);
    prv_schedule();
  } else {
    prv_show_reminder(cookie);
  }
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
    parts |= PartZmanim;
  }
  if ((tuple = prv_find_bytes(message, MESSAGE_KEY_Quiet))) {
    model_set_quiet(&s_model, tuple->value->data, tuple->length);
    parts |= PartQuiet;
  }
  if ((tuple = prv_find_bytes(message, MESSAGE_KEY_Weather))) {
    model_set_weather(&s_model, tuple->value->data, tuple->length);
    parts |= PartWeather;
  }
  if ((tuple = dict_find(message, MESSAGE_KEY_Israel))) model_set_israel(&s_model, tuple->value->uint8 != 0);
  if ((tuple = dict_find(message, MESSAGE_KEY_Levana))) model_set_levana_days(&s_model, tuple->value->uint8);
  if ((tuple = dict_find(message, MESSAGE_KEY_NightHour))) model_set_night_hour(&s_model, tuple->value->int32);
  if ((tuple = dict_find(message, MESSAGE_KEY_Location)) && tuple->type == TUPLE_CSTRING) {
    model_set_location(&s_model, tuple->value->cstring);
  }
  s_received |= parts;
  if (s_received == AllParts) {
    model_set_updated(&s_model, time(NULL));
    s_received = 0;
  }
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
  layer_set_update_proc(s_layer, prv_update_page);
  layer_add_child(root, s_layer);
  touch_service_subscribe(prv_touched, NULL);
  prv_update_ticking();
}

static void prv_window_unload(Window *window) {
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
  s_reminder_window = window_create();
  window_set_click_config_provider(s_reminder_window, prv_configure_reminder_clicks);
  window_set_window_handlers(s_reminder_window,
                             (WindowHandlers){.load = prv_reminder_load, .unload = prv_reminder_unload});

  app_message_register_inbox_received(prv_message_received);
  app_message_register_inbox_dropped(prv_message_dropped);
  app_message_open(INBOX_SIZE, OUTBOX_SIZE);
  wakeup_service_subscribe(prv_woke_up);
  connection_service_subscribe((ConnectionHandlers){.pebble_app_connection_handler = prv_connection_changed});
  prv_schedule();

  WakeupId id;
  int32_t cookie = 0;
  if (launch_reason() == APP_LAUNCH_WAKEUP && wakeup_get_launch_event(&id, &cookie) && cookie == NIGHT_COOKIE) {
    if (!connection_service_peek_pebble_app_connection()) return;
    update_begin(AllParts, prv_close);
    window_stack_push(s_window, false);
  } else if (launch_reason() == APP_LAUNCH_WAKEUP) {
    // Only the reminder opens, so closing it returns to the watchface.
    prv_show_reminder(cookie);
  } else {
    window_stack_push(s_window, true);
  }
}

static void prv_deinit(void) {
  app_message_deregister_callbacks();
  window_destroy(s_reminder_window);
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
