var Clay = require('@rebble/clay');
var config = require('./config');
var hebcal = require('./common/hebcal');
var phone = require('./common/phone');

var clay = new Clay(config, null, { autoHandleEvents: false });

var SETTINGS_KEY = 'wagon-settings';

// The game only needs to know when the horses rest.
function refresh() {
  phone.findPlace(phone.load(SETTINGS_KEY), function (place) {
    phone.getJson(hebcal.candlesUrl(place, new Date()), function (answer) {
      phone.send({ Quiet: hebcal.quietBytes(answer, Math.floor(Date.now() / 1000)) });
    });
  });
}

Pebble.addEventListener('ready', function () {
  phone.send({ Ready: 1 });
});
Pebble.addEventListener('appmessage', function (event) {
  if ('NeedData' in event.payload) refresh();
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
  phone.send({ NightHour: Number(values.NightHour.value) });
  refresh();
});
