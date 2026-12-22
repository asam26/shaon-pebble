#include <pebble.h>

#include "common/draw.h"
#include "common/update.h"
#include "screens.h"

#define INBOX_SIZE 256
#define OUTBOX_SIZE 64
#define FRAME_MS 50
// A pause longer than this, such as for a notification, does not move the wagon.
#define LONGEST_FRAME_MS 120
#define SWIPE_PIXELS 24
#define NIGHT_MINUTE 20
// The candle lightings last two months, so most nights need no update.
#define UPDATE_EVERY_SECONDS (14 * SECONDS_PER_DAY)

enum { PartQuiet = 1 };

typedef enum { PlaceTitle, PlaceRide, PlaceArrival } Place;

static Window *s_window;
static Layer *s_layer;
static AppTimer *s_frame_timer;
static Model s_model;
static Art s_art;
static Place s_place;
static Ride s_ride;
static int64_t s_last_frame;
static GPoint s_touch_start;

// ---- Drawing ----

static void prv_update_layer(Layer *layer, GContext *ctx) {
  draw_clear(ctx, layer);
  if (model_resting(&s_model, time(NULL))) {
    screen_rest(ctx, &s_art, s_model.hebrew);
  } else if (s_place == PlaceRide) {
    screen_ride(ctx, &s_art, &s_ride);
  } else if (s_place == PlaceArrival) {
    screen_arrival(ctx, &s_art, s_model.hebrew, &STORIES[s_model.story]);
  } else {
    screen_title(ctx, &s_art, s_model.hebrew);
  }
}

// ---- The ride ----

static int64_t prv_now_ms(void) {
  time_t seconds;
  uint16_t milliseconds;
  time_ms(&seconds, &milliseconds);
  return (int64_t)seconds * 1000 + milliseconds;
}

static void prv_go(Place place) {
  s_place = place;
  if (s_frame_timer) app_timer_cancel(s_frame_timer);
  s_frame_timer = NULL;
  layer_mark_dirty(s_layer);
}

static void prv_next_frame(void *context) {
  const int64_t now = prv_now_ms();
  const int64_t passed = now - s_last_frame;
  s_last_frame = now;
  s_frame_timer = NULL;
  if (model_resting(&s_model, time(NULL))) {
    prv_go(PlaceTitle);
    return;
  }
  if (passed > 0 && ride_step(&s_ride, passed > LONGEST_FRAME_MS ? LONGEST_FRAME_MS : (int)passed)) {
    vibes_short_pulse();
  }
  if (ride_arrived(&s_ride)) {
    model_tell_story(&s_model);
    prv_go(PlaceArrival);
    return;
  }
  layer_mark_dirty(s_layer);
  s_frame_timer = app_timer_register(FRAME_MS, prv_next_frame, NULL);
}

static void prv_start_ride(void) {
  prv_go(PlaceRide);
  ride_start(&s_ride, (uint32_t)rand());
  s_last_frame = prv_now_ms();
  light_enable_interaction();
  s_frame_timer = app_timer_register(FRAME_MS, prv_next_frame, NULL);
}

// The ride waits while a notification covers it.
static void prv_focus_changed(bool in_focus) {
  if (s_place != PlaceRide) return;
  if (s_frame_timer) app_timer_cancel(s_frame_timer);
  s_frame_timer = NULL;
  s_last_frame = prv_now_ms();
  if (in_focus) s_frame_timer = app_timer_register(FRAME_MS, prv_next_frame, NULL);
}

// ---- Buttons and touch ----

// Up and Down steer. Before and after the ride they switch the language.
static void prv_step(int step) {
  if (s_place == PlaceRide) {
    ride_steer(&s_ride, step);
  } else {
    model_set_hebrew(&s_model, !s_model.hebrew);
    layer_mark_dirty(s_layer);
  }
}

static void prv_up_clicked(ClickRecognizerRef recognizer, void *context) { prv_step(-1); }

static void prv_down_clicked(ClickRecognizerRef recognizer, void *context) { prv_step(1); }

static void prv_select_clicked(ClickRecognizerRef recognizer, void *context) {
  if (s_place != PlaceRide && !model_resting(&s_model, time(NULL))) prv_start_ride();
}

static void prv_back_clicked(ClickRecognizerRef recognizer, void *context) {
  if (s_place == PlaceTitle) {
    window_stack_pop(true);
  } else {
    prv_go(PlaceTitle);
  }
}

static void prv_configure_clicks(void *context) {
  window_raw_click_subscribe(BUTTON_ID_UP, prv_up_clicked, NULL, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, prv_down_clicked, NULL, NULL);
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_clicked);
  window_single_click_subscribe(BUTTON_ID_BACK, prv_back_clicked);
}

// During the ride, a finger moving up or down steers that way.
static void prv_touched(const TouchEvent *event, void *context) {
  if (event->type == TouchEvent_Touchdown) s_touch_start = GPoint(event->x, event->y);
  if (event->type != TouchEvent_Liftoff || event->non_navigational || s_place != PlaceRide) return;
  const int down = event->y - s_touch_start.y;
  if (abs(down) >= SWIPE_PIXELS) ride_steer(&s_ride, down > 0 ? 1 : -1);
}

// ---- Phone ----

static void prv_schedule(void) {
  time_t from = time(NULL);
  if (!model_needs_update(&s_model, from)) from += UPDATE_EVERY_SECONDS;
  wakeup_cancel_all();
  update_schedule_night(&s_model.times, s_model.night_hour, NIGHT_MINUTE, from);
}

// The phone is asked only at night, or when candle lightings are running out.
static void prv_ask_phone(void) {
  if (!update_running() && !model_needs_update(&s_model, time(NULL))) return;
  DictionaryIterator *message;
  if (app_message_outbox_begin(&message) != APP_MSG_OK) return;
  dict_write_uint8(message, MESSAGE_KEY_NeedData, 1);
  app_message_outbox_send();
}

static void prv_message_received(DictionaryIterator *message, void *context) {
  const Tuple *tuple;
  uint8_t parts = 0;
  if (dict_find(message, MESSAGE_KEY_Ready)) prv_ask_phone();
  if ((tuple = dict_find(message, MESSAGE_KEY_Quiet)) && tuple->type == TUPLE_BYTE_ARRAY) {
    model_set_quiet(&s_model, tuple->value->data, tuple->length);
    parts |= PartQuiet;
  }
  if ((tuple = dict_find(message, MESSAGE_KEY_NightHour))) model_set_night_hour(&s_model, tuple->value->int32);
  prv_schedule();
  if (s_layer) layer_mark_dirty(s_layer);
  update_received(parts);
}

// After the update that opened the app.
static void prv_close(bool complete) { window_stack_pop_all(false); }

static void prv_woke_up(WakeupId id, int32_t cookie) {
  update_begin(PartQuiet, NULL);
  prv_ask_phone();
  prv_schedule();
}

// ---- Life cycle ----

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, prv_update_layer);
  layer_add_child(root, s_layer);
  touch_service_subscribe(prv_touched, NULL);
}

static void prv_window_unload(Window *window) {
  if (s_frame_timer) app_timer_cancel(s_frame_timer);
  s_frame_timer = NULL;
  touch_service_unsubscribe();
  layer_destroy(s_layer);
  s_layer = NULL;
}

static void prv_init(void) {
  srand((unsigned)time(NULL));
  model_load(&s_model);
  art_load(&s_art);
  s_window = window_create();
  window_set_click_config_provider(s_window, prv_configure_clicks);
  window_set_window_handlers(s_window, (WindowHandlers){.load = prv_window_load, .unload = prv_window_unload});

  app_message_register_inbox_received(prv_message_received);
  app_message_open(INBOX_SIZE, OUTBOX_SIZE);
  wakeup_service_subscribe(prv_woke_up);
  app_focus_service_subscribe(prv_focus_changed);
  prv_schedule();

  if (launch_reason() == APP_LAUNCH_WAKEUP) {
    if (!connection_service_peek_pebble_app_connection()) return;
    update_begin(PartQuiet, prv_close);
  }
  window_stack_push(s_window, launch_reason() != APP_LAUNCH_WAKEUP);
}

static void prv_deinit(void) {
  app_message_deregister_callbacks();
  window_destroy(s_window);
  art_unload(&s_art);
}

int main(void) {
  prv_init();
  // A nightly update without the phone opens nothing.
  if (window_stack_get_top_window()) app_event_loop();
  prv_deinit();
}
