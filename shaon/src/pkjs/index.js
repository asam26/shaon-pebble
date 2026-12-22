var Clay = require('@rebble/clay');
var config = require('./config');
var hebcal = require('./common/hebcal');
var phone = require('./common/phone');
var weather = require('./weather');

var clay = new Clay(config, null, { autoHandleEvents: false });

var SETTINGS_KEY = 'shaon-settings';

function refreshWeather(settings, place) {
  phone.getJson(weather.weatherUrl(place, settings.units), function (answer) {
    phone.send({ Weather: weather.weatherBytes(answer, Math.floor(Date.now() / 1000)) });
  });
}

// "New York", or "40.71 N 74.01 W" when only the coordinates are known.
function placeName(place, city) {
  if (city) return city;
  return Math.abs(place.latitude).toFixed(2) + (place.latitude < 0 ? ' S ' : ' N ') +
    Math.abs(place.longitude).toFixed(2) + (place.longitude < 0 ? ' W' : ' E');
}

function refresh() {
  var settings = phone.load(SETTINGS_KEY);
  phone.findPlace(settings, function (place) {
    var today = new Date();
    if (!place.zip) refreshWeather(settings, place);
    phone.getJson(hebcal.zmanimUrl(place, today), function (answer) {
      phone.send({ Zmanim: hebcal.zmanimBytes(answer, settings.shema), Israel: hebcal.inIsrael(place) ? 1 : 0 });
      phone.send({ Location: placeName(place, place.zip && answer.location.city) });
      // Hebcal also says where a zip code is, which the weather needs.
      if (place.zip) refreshWeather(settings, answer.location);
    });
    phone.getJson(hebcal.candlesUrl(place, today), function (answer) {
      phone.send({ Quiet: hebcal.quietBytes(answer, Math.floor(Date.now() / 1000)) });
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
    shema: values.Shema.value,
    units: values.Units.value
  }));
  phone.send({ Levana: values.Levana.value === '7' ? 7 : 3, NightHour: Number(values.NightHour.value) });
  refresh();
});
