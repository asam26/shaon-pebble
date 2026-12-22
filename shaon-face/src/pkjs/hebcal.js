// Turns Hebcal's sun times into the byte array the watch stores. No network or
// Pebble calls here, so test/ can run it in Node.

var SUN_DAYS = 14;

function pad(n) {
  return (n < 10 ? '0' : '') + n;
}

function isoDate(date) {
  return date.getFullYear() + '-' + pad(date.getMonth() + 1) + '-' + pad(date.getDate());
}

function addDays(date, days) {
  return new Date(date.getFullYear(), date.getMonth(), date.getDate() + days, 12);
}

// A place is {zip: '10001'} or {latitude, longitude, tzid}.
function placeQuery(place) {
  if (place.zip) return 'zip=' + encodeURIComponent(place.zip);
  return 'latitude=' + place.latitude + '&longitude=' + place.longitude +
    '&tzid=' + encodeURIComponent(place.tzid);
}

function sunUrl(place, today) {
  return 'https://www.hebcal.com/zmanim?cfg=json&' + placeQuery(place) +
    '&start=' + isoDate(addDays(today, -1)) + '&end=' + isoDate(addDays(today, SUN_DAYS - 2));
}

function epoch(iso) {
  return Math.floor(Date.parse(iso) / 1000);
}

function pushTime(bytes, seconds) {
  bytes.push(seconds & 255, (seconds >>> 8) & 255, (seconds >>> 16) & 255, (seconds >>> 24) & 255);
}

function sunBytes(answer) {
  var bytes = [];
  var sunrise = answer.times.sunrise;
  var sunset = answer.times.sunset;
  Object.keys(sunrise).sort().slice(0, SUN_DAYS).forEach(function (day) {
    if (!sunrise[day] || !sunset[day]) return;
    pushTime(bytes, epoch(sunrise[day]));
    pushTime(bytes, epoch(sunset[day]));
  });
  return bytes;
}

module.exports = { sunUrl: sunUrl, sunBytes: sunBytes };
