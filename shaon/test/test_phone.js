// Runs the built phone side in Node with a stand-in phone, watch, Hebcal and
// Open-Meteo. Run `pebble build` first.
var assert = require('assert');

var handlers = {};
var sent = [];
var urls = [];
var stored = {};

var DAY = '2026-12-22';
var NEXT = '2026-12-23';
function times(clock) {
  var days = {};
  days[DAY] = DAY + 'T' + clock + ':00-05:00';
  days[NEXT] = null;
  return days;
}
var zmanim = {
  location: { city: 'New York', latitude: 40.7508, longitude: -73.996122, tzid: 'America/New_York' },
  times: {
    sunrise: times('07:17'), alotHaShachar: times('05:49'), sofZmanShma: times('09:36'), sofZmanShmaMGA: times('09:00'),
    sofZmanTfilla: times('10:22'), sofZmanTfillaMGA: times('09:58'),
    chatzot: times('11:55'), minchaGedola: times('12:18'), sunset: times('16:32'), tzeit85deg: times('17:18')
  }
};
// Rosh Hashanah running into Shabbat, then Chanukah candles, which do not count.
var candles = {
  items: [
    { category: 'candles', date: '2099-09-10T18:50:00-04:00' },
    { category: 'candles', date: '2099-09-11T18:48:00-04:00' },
    { category: 'havdalah', date: '2099-09-12T19:50:00-04:00' },
    { category: 'holiday', date: '2099-12-14T17:00:00-05:00', title: 'Chanukah: 1 Candle' },
    { category: 'candles', date: '2099-12-18T16:12:00-05:00' }
  ]
};
var forecast = {
  daily: {
    weather_code: [73, 3, 61, 0, 95, 1], temperature_2m_max: [-3.6, 44, 39, 35, 33, 37],
    temperature_2m_min: [-12.2, 30, 28, 27, 20, 25], precipitation_probability_max: [80, 0, 95, null, 40, 5],
    wind_speed_10m_max: [9.2, 5, 5, 5, 5, 5], wind_direction_10m_dominant: [350, 90, 180, 270, 45, 0]
  }
};

global.localStorage = {
  getItem: function (key) { return key in stored ? stored[key] : null; },
  setItem: function (key, value) { stored[key] = String(value); }
};
Object.defineProperty(global, 'navigator', {
  configurable: true,
  value: { geolocation: { getCurrentPosition: function (done) { done({ coords: { latitude: 40.71274, longitude: -74.00602 } }); } } }
});
global.Pebble = {
  platform: 'pypkjs',
  addEventListener: function (name, handler) { handlers[name] = handler; },
  sendAppMessage: function (message, onDelivered) { sent.push(message); onDelivered(); },
  openURL: function () {},
  getActiveWatchInfo: function () { return { platform: 'gabbro' }; },
  getAccountToken: function () { return ''; },
  getWatchToken: function () { return ''; }
};
global.XMLHttpRequest = function () {
  this.open = function (method, url) {
    urls.push(url);
    this.answer = /open-meteo/.test(url) ? forecast : (/\/zmanim/.test(url) ? zmanim : candles);
  };
  this.send = function () {
    this.status = 200;
    this.responseText = JSON.stringify(this.answer);
    this.onload();
  };
};

global.window = global;
require('../build/pebble-js-app.js');

function find(key) {
  return sent.filter(function (message) { return key in message; }).pop();
}
function u32(bytes, at) { return bytes[at] + bytes[at + 1] * 256 + bytes[at + 2] * 65536 + bytes[at + 3] * 16777216; }
function i16(bytes, at) { return (bytes[at] | bytes[at + 1] << 8) << 16 >> 16; }
function clear() { sent = []; urls = []; }

// The watch has nothing, so everything is sent.
handlers.ready();
assert.deepStrictEqual(sent, [{ Ready: 1 }]);
handlers.appmessage({ payload: { NeedData: 1 } });
assert.strictEqual(urls.length, 3);
assert(urls.every(function (url) { return /latitude=40\.71&longitude=-74\.01&/.test(url); }));

// One complete day; the day without times is left out.
var bytes = find('Zmanim').Zmanim;
assert.strictEqual(bytes.length, 18);
assert.strictEqual(u32(bytes, 0), Date.parse('2026-12-22T12:17:00Z') / 1000);
assert.deepStrictEqual([4, 6, 8, 10, 12, 14, 16].map(function (at) { return i16(bytes, at); }), [-88, 139, 185, 278, 301, 555, 601]);

assert.strictEqual(find('Location').Location, '40.71 N 74.01 W');

var quiet = find('Quiet').Quiet;
assert.strictEqual(quiet.length, 16);
assert.strictEqual(u32(quiet, 4), u32(quiet, 8));

var weather = find('Weather').Weather;
assert.strictEqual(weather.length, 52);
assert.deepStrictEqual([weather[4], i16(weather, 5), i16(weather, 7)], [3, -4, -12]);
assert.deepStrictEqual(weather.slice(9, 15), [80, 9, 0, 1, 44, 0]);

clear();

// New settings send it all again, with the zip code's own location for the weather.
handlers.webviewclosed({ response: encodeURIComponent(JSON.stringify({
  Place: { value: 'zip' }, Zip: { value: ' 10001 ' }, Shema: { value: 'mga' }, Levana: { value: '7' }, Units: { value: 'metric' }, NightHour: { value: '2' }
})) });
assert.strictEqual(find('Levana').Levana, 7);
assert.strictEqual(i16(find('Zmanim').Zmanim, 6), 103);
assert.strictEqual(find('Location').Location, 'New York');
assert.strictEqual(find('NightHour').NightHour, 2);
assert(urls.some(function (url) { return /hebcal\?.*geo=zip&zip=10001/.test(url); }));
assert(urls.some(function (url) { return /open-meteo.*latitude=40\.7508/.test(url) && !/fahrenheit/.test(url); }));

// Closing the page without saving changes nothing.
clear();
handlers.webviewclosed({ response: '' });
assert.strictEqual(sent.length + urls.length, 0);

console.log('All phone checks passed');
