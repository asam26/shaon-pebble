var Clay = require('@rebble/clay');
var config = require('./config');
var hebcal = require('./common/hebcal');
var mizrach = require('./mizrach');
var parashot = require('./parashot');
var phone = require('./common/phone');

var clay = new Clay(config, null, { autoHandleEvents: false });

var SETTINGS_KEY = 'hitbonenut-settings';

function refresh() {
  var settings = phone.load(SETTINGS_KEY);
  phone.findPlace(settings, function (place) {
    var today = new Date();
    phone.getJson(hebcal.zmanimUrl(place, today), function (answer) {
      // Hebcal also says where a zip code is.
      var at = place.zip ? answer.location : place;
      phone.send({
        Zmanim: hebcal.zmanimBytes(answer, settings.customs),
        Israel: hebcal.inIsrael(place) ? 1 : 0,
        Mizrach: mizrach.mizrachBytes(Number(at.latitude), Number(at.longitude), today)
      });
    });
    phone.getJson(hebcal.candlesUrl(place, today, true), function (answer) {
      phone.send({
        Quiet: hebcal.quietBytes(answer, Math.floor(Date.now() / 1000)),
        Parashot: parashot.parashotBytes(answer, hebcal.isoDate(today))
      });
    });
  });
}

Pebble.addEventListener('ready', function () {
  // The watch answers with NeedData when it wants an update, mostly at night.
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
    zip: String(values.Zip.value).trim(),
    customs: values.Customs.value
  }));
  phone.send({ NightHour: Number(values.NightHour.value) });
  refresh();
});
