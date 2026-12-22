var Clay = require('@rebble/clay');
var config = require('./config');
var hebcal = require('./hebcal');
var phone = require('./common/phone');

var clay = new Clay(config, null, { autoHandleEvents: false });

var SETTINGS_KEY = 'shaon-settings';

function refresh() {
  phone.findPlace(phone.load(SETTINGS_KEY), function (place) {
    phone.getJson(hebcal.sunUrl(place, new Date()), function (answer) {
      phone.send({ Sun: hebcal.sunBytes(answer) });
    });
  });
}

Pebble.addEventListener('ready', function () {
  // The watch answers with NeedData when it wants an update, mostly at night.
  phone.send({ Ready: 1 });
});
Pebble.addEventListener('appmessage', function (event) {
  if (event.payload.NeedData) refresh();
});
Pebble.addEventListener('showConfiguration', function () {
  Pebble.openURL(clay.generateUrl());
});
Pebble.addEventListener('webviewclosed', function (event) {
  if (!event || !event.response) return;
  var values = clay.getSettings(event.response, false);
  localStorage.setItem(SETTINGS_KEY, JSON.stringify({
    place: values.Place.value,
    zip: String(values.Zip.value).trim()
  }));
  phone.send({ Hebrew: values.Hebrew.value === '1' ? 1 : 0, NightHour: Number(values.NightHour.value) });
  refresh();
});
