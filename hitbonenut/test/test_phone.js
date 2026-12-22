// Runs the built phone side in Node with a stand-in phone, watch and Hebcal. Run
// `pebble build` first.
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
    { category: 'parashat', date: '2001-01-06', title: 'Parashat Vayigash' },
    { category: 'parashat', date: '2099-05-23', title: 'Parashat Achrei Mot-Kedoshim' },
    { category: 'parashat', date: '2099-10-03', title: 'Parashat Ha’azinu' },
    { category: 'candles', date: '2099-12-18T16:12:00-05:00' }
  ]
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
    this.answer = /\/zmanim/.test(url) ? zmanim : candles;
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
assert.strictEqual(urls.length, 2);
assert(urls.some(function (url) { return /hebcal\?.*&s=on/.test(url); }));

var bytes = find('Zmanim').Zmanim;
assert.strictEqual(bytes.length, 18);
assert.deepStrictEqual([4, 6, 8, 10, 12, 14, 16].map(function (at) { return i16(bytes, at); }), [-88, 139, 185, 278, 301, 555, 601]);
assert.strictEqual(find('Quiet').Quiet.length, 16);

// From New York, Jerusalem is northeast by east and a compass points west of north.
var mizrach = find('Mizrach').Mizrach;
assert(Math.abs(i16(mizrach, 0) - 542) < 5, 'bearing ' + i16(mizrach, 0));
assert(Math.abs(i16(mizrach, 2) + 125) < 8, 'declination ' + i16(mizrach, 2));

// Past weeks are left out, and two portions read together carry a flag.
var parashot = find('Parashot').Parashot;
assert.strictEqual(parashot.length, 6);
assert.strictEqual((parashot[0] + parashot[1] * 256) * 86400000, Date.parse('2099-05-23T00:00:00Z'));
assert.strictEqual(parashot[2], 28 + 128);
assert.strictEqual(parashot[5], 52);

clear();

// New settings send it all again.
handlers.webviewclosed({ response: encodeURIComponent(JSON.stringify({
  Place: { value: 'zip' }, Zip: { value: ' 10001 ' }, Customs: { value: 'mga' }, NightHour: { value: '2' }
})) });
assert.strictEqual(find('NightHour').NightHour, 2);
assert.strictEqual(i16(find('Zmanim').Zmanim, 6), 103);
assert.strictEqual(i16(find('Zmanim').Zmanim, 8), 161);
assert(Math.abs(i16(find('Mizrach').Mizrach, 0) - 542) < 5);
assert(urls.every(function (url) { return /zip=10001/.test(url); }));

// Closing the page without saving changes nothing.
clear();
handlers.webviewclosed({ response: '' });
assert.strictEqual(sent.length + urls.length, 0);

console.log('All phone checks passed');
