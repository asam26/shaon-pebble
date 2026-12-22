#include <pebble.h>

#include "dial.h"
#include "store.h"

#define INBOX_SIZE 256
#define OUTBOX_SIZE 64
#define ASK_EVERY_MINUTES 10

static Window *s_window;
static Layer *s_dial_layer;
static Store s_store;
static int s_battery_percent;

static void prv_update_dial(Layer *layer, GContext *ctx) {
  dial_draw(ctx, layer_get_bounds(layer), &s_store, time(NULL), s_battery_percent);
}

static void prv_ask_phone(void) {
  if (!connection_service_peek_pebble_app_connection() || !store_needs_data(&s_store, time(NULL))) return;
  DictionaryIterator *message;
  if (app_message_outbox_begin(&message) != APP_MSG_OK) return;
  dict_write_uint8(message, MESSAGE_KEY_NeedData, 1);
  app_message_outbox_send();
}

static void prv_minute_changed(struct tm *now, TimeUnits changed) {
  layer_mark_dirty(s_dial_layer);
  if (now->tm_min % ASK_EVERY_MINUTES == 0) prv_ask_phone();
}

static void prv_battery_changed(BatteryChargeState state) {
  s_battery_percent = state.charge_percent;
  layer_mark_dirty(s_dial_layer);
}

static void prv_message_received(DictionaryIterator *message, void *context) {
  if (dict_find(message, MESSAGE_KEY_Ready)) prv_ask_phone();

  const Tuple *sun = dict_find(message, MESSAGE_KEY_Sun);
  if (sun && sun->type == TUPLE_BYTE_ARRAY) store_set_sun(&s_store, sun->value->data, sun->length);

  const Tuple *hebrew = dict_find(message, MESSAGE_KEY_Hebrew);
  if (hebrew) store_set_hebrew(&s_store, hebrew->value->uint8 != 0);

  const Tuple *night_hour = dict_find(message, MESSAGE_KEY_NightHour);
  if (night_hour) store_set_night_hour(&s_store, night_hour->value->int32);

  layer_mark_dirty(s_dial_layer);
}

static void prv_message_dropped(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_WARNING, "Message dropped: %d", (int)reason);
}

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_dial_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_dial_layer, prv_update_dial);
  layer_add_child(root, s_dial_layer);
}

static void prv_window_unload(Window *window) { layer_destroy(s_dial_layer); }

static void prv_init(void) {
  store_load(&s_store);
  dial_init();
  s_battery_percent = battery_state_service_peek().charge_percent;

  s_window = window_create();
  window_set_window_handlers(s_window,
                             (WindowHandlers){.load = prv_window_load, .unload = prv_window_unload});
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, prv_minute_changed);
  battery_state_service_subscribe(prv_battery_changed);
  app_message_register_inbox_received(prv_message_received);
  app_message_register_inbox_dropped(prv_message_dropped);
  app_message_open(INBOX_SIZE, OUTBOX_SIZE);
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  battery_state_service_unsubscribe();
  window_destroy(s_window);
  dial_deinit();
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
