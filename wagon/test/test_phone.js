// Runs the built phone side in Node with a stand-in phone, watch and Hebcal. Run
// `pebble build` first.
var assert = require('assert');

var handlers = {};
var sent = [];
var urls = [];
var stored = {};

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
    this.answer = candles;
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
function clear() { sent = []; urls = []; }

handlers.ready();
assert.deepStrictEqual(sent, [{ Ready: 1 }]);
handlers.appmessage({ payload: { NeedData: 1 } });
assert.strictEqual(urls.length, 1);
assert(/hebcal\?.*&s=off.*latitude=40\.71&/.test(urls[0]));
// Two days run together, so they are two spans. The last one has no end yet.
assert.strictEqual(find('Quiet').Quiet.length, 16);

clear();
handlers.webviewclosed({ response: encodeURIComponent(JSON.stringify({
  Place: { value: 'zip' }, Zip: { value: ' 10001 ' }, NightHour: { value: '2' }
})) });
assert.strictEqual(find('NightHour').NightHour, 2);
assert(/zip=10001/.test(urls[0]));

// Closing the page without saving changes nothing.
clear();
handlers.webviewclosed({ response: '' });
assert.strictEqual(sent.length + urls.length, 0);

console.log('All phone checks passed');
