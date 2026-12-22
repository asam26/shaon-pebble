// What the phone side of every Shaon app needs: saved values, messages to the
// watch, web requests and the place the times are for.

var PLACE_KEY = 'last-place';
var REQUEST_TIMEOUT_MS = 30000;
var LOCATION_OPTIONS = { enableHighAccuracy: false, timeout: 30000, maximumAge: 30 * 60 * 1000 };

function load(key) {
  try {
    return JSON.parse(localStorage.getItem(key)) || {};
  } catch (error) {
    return {};
  }
}

// The watch takes one message at a time.
var queue = [];

function sendNext() {
  var next = queue[0];
  function finish(delivered) {
    queue.shift();
    if (!delivered) console.log('The watch did not take: ' + Object.keys(next).join(', '));
    if (queue.length) sendNext();
  }
  Pebble.sendAppMessage(next, function () { finish(true); }, function () { finish(false); });
}

function send(message) {
  queue.push(message);
  if (queue.length === 1) sendNext();
}

function getJson(url, onAnswer) {
  var host = url.split('/')[2];
  var request = new XMLHttpRequest();
  request.open('GET', url);
  request.timeout = REQUEST_TIMEOUT_MS;
  request.onload = function () {
    if (request.status !== 200) {
      console.log(host + ' answered ' + request.status);
      return;
    }
    var answer;
    try {
      answer = JSON.parse(request.responseText);
    } catch (error) {
      console.log(host + ' sent something other than JSON');
      return;
    }
    onAnswer(answer);
  };
  request.onerror = request.ontimeout = function () {
    console.log('Could not reach ' + host);
  };
  request.send();
}

// The phone's time zone, or a fixed offset where the name is not available. Etc
// zones count backward: New York in winter is Etc/GMT+5.
function timeZone() {
  try {
    var name = Intl.DateTimeFormat().resolvedOptions().timeZone;
    if (name) return name;
  } catch (error) { /* fall through */ }
  var hours = Math.round(new Date().getTimezoneOffset() / 60);
  return hours === 0 ? 'UTC' : 'Etc/GMT' + (hours > 0 ? '+' : '') + hours;
}

// Gives {zip} or {latitude, longitude, tzid}, by the settings page.
function findPlace(settings, onPlace) {
  if (settings.place === 'zip' && /^\d{5}$/.test(settings.zip || '')) {
    onPlace({ zip: settings.zip });
    return;
  }
  navigator.geolocation.getCurrentPosition(function (position) {
    var place = {
      latitude: position.coords.latitude.toFixed(2),
      longitude: position.coords.longitude.toFixed(2),
      tzid: timeZone()
    };
    localStorage.setItem(PLACE_KEY, JSON.stringify(place));
    onPlace(place);
  }, function (error) {
    // A sleeping phone may not say where it is. It is most likely still there.
    console.log('No location: ' + error.message);
    var last = load(PLACE_KEY);
    if (last.tzid) onPlace(last);
  }, LOCATION_OPTIONS);
}

module.exports = {
  load: load,
  send: send,
  getJson: getJson,
  findPlace: findPlace
};
