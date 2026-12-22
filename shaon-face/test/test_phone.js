// Runs the built phone side in Node with a stand-in phone, watch and Hebcal.
// Run `pebble build` first.
var assert = require('assert');

var handlers = {};
var sent = [];
var urls = [];
var stored = {};
var opened;
var answer = {
  times: {
    sunrise: { '2026-12-22': '2026-12-22T07:17:00-05:00', '2026-12-21': '2026-12-21T07:17:00-05:00', '2026-12-23': null },
    sunset: { '2026-12-21': '2026-12-21T16:32:00-05:00', '2026-12-22': '2026-12-22T16:32:00-05:00', '2026-12-23': null }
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
  openURL: function (url) { opened = url; },
  getActiveWatchInfo: function () { return { platform: 'gabbro' }; },
  getAccountToken: function () { return ''; },
  getWatchToken: function () { return ''; }
};
global.XMLHttpRequest = function () {
  this.open = function (method, url) { urls.push(url); };
  this.send = function () {
    this.status = 200;
    this.responseText = JSON.stringify(answer);
    this.onload();
  };
};

global.window = global;
require('../build/pebble-js-app.js');

// Nothing is looked up until the watch asks.
handlers.ready();
assert.deepStrictEqual(sent, [{ Ready: 1 }]);
assert.strictEqual(urls.length, 0);
handlers.appmessage({ payload: { NeedData: 1 } });
assert.match(urls[0], /^https:\/\/www\.hebcal\.com\/zmanim\?cfg=json&latitude=40\.71&longitude=-74\.01&tzid=/);
assert.match(urls[0], /&start=\d{4}-\d\d-\d\d&end=\d{4}-\d\d-\d\d$/);

// Two days in date order; the day without a sunrise is left out.
var bytes = sent[1].Sun;
assert.strictEqual(bytes.length, 16);
function time(at) { return bytes[at] + bytes[at + 1] * 256 + bytes[at + 2] * 65536 + bytes[at + 3] * 16777216; }
assert.strictEqual(time(0), Date.parse('2026-12-21T12:17:00Z') / 1000);
assert.strictEqual(time(12), Date.parse('2026-12-22T21:32:00Z') / 1000);

// A sleeping phone may not say where it is, and then its last place is used.
navigator.geolocation.getCurrentPosition = function (done, failed) { failed({ message: 'asleep' }); };
handlers.appmessage({ payload: { NeedData: 1 } });
assert.strictEqual(urls[1], urls[0]);

handlers.showConfiguration();
assert.match(opened, /^data:text\/html|^https?:/);

handlers.webviewclosed({ response: encodeURIComponent(JSON.stringify({
  Hebrew: { value: '0' }, Place: { value: 'zip' }, Zip: { value: ' 10001 ' }, NightHour: { value: '4' }
})) });
assert.deepStrictEqual(sent[3], { Hebrew: 0, NightHour: 4 });
assert.match(urls[2], /zmanim\?cfg=json&zip=10001&start=/);

// Closing the page without saving changes nothing.
handlers.webviewclosed({ response: '' });
assert.strictEqual(sent.length, 5);

console.log('All phone checks passed');
