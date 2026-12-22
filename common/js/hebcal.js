// Turns Hebcal's answers into the byte arrays the watch stores. No network or
// Pebble calls here.

var bytesOf = require('./bytes');

var ZMANIM_DAYS = 14;
var EVENT_DAYS = 60;
// A saved value on the watch holds 256 bytes, and a span takes 8.
var MAX_SPANS = 24;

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

function inIsrael(place) {
  return place.tzid === 'Asia/Jerusalem';
}

function zmanimUrl(place, today) {
  return 'https://www.hebcal.com/zmanim?cfg=json&' + placeQuery(place) +
    '&start=' + isoDate(addDays(today, -1)) + '&end=' + isoDate(addDays(today, ZMANIM_DAYS - 2));
}

// Candle lightings, and with `withParasha` also the weekly Torah portions. Starts
// three days back, so a holiday already under way keeps its beginning.
function candlesUrl(place, today, withParasha) {
  return 'https://www.hebcal.com/hebcal?cfg=json&v=1&maj=on&min=off&mod=off&nx=off&ss=off&mf=off' +
    '&o=off&leyning=off&c=on&M=on&s=' + (withParasha ? 'on' : 'off') + (inIsrael(place) ? '&i=on' : '') +
    '&geo=' + (place.zip ? 'zip' : 'pos') + '&' + placeQuery(place) +
    '&start=' + isoDate(addDays(today, -3)) + '&end=' + isoDate(addDays(today, EVENT_DAYS));
}

function epoch(iso) {
  return Math.floor(Date.parse(iso) / 1000);
}

// Each day is its sunrise, then the other times in minutes from sunrise. `shema`
// is 'gra' or 'mga', and also decides the latest morning Amidah.
function zmanimBytes(answer, shema) {
  var times = answer.times;
  var others = [
    times.alotHaShachar,
    shema === 'mga' ? times.sofZmanShmaMGA : times.sofZmanShma,
    shema === 'mga' ? times.sofZmanTfillaMGA : times.sofZmanTfilla,
    times.chatzot,
    times.minchaGedola,
    times.sunset,
    times.tzeit85deg
  ];
  var bytes = [];
  Object.keys(times.sunrise).sort().slice(0, ZMANIM_DAYS).forEach(function (day) {
    // Far enough north there are days without a dawn or a nightfall. They are left out.
    var complete = times.sunrise[day] && others.every(function (time) { return time && time[day]; });
    if (!complete) return;
    var sunrise = epoch(times.sunrise[day]);
    bytesOf.u32(bytes, sunrise);
    others.forEach(function (time) {
      bytesOf.u16(bytes, Math.round((epoch(time[day]) - sunrise) / 60));
    });
  });
  return bytes;
}

// Every candle lighting opens a span. It ends at the next candle lighting when
// days run together, or at havdalah. Chanukah candles have their own category, so
// they never open one.
function quietSpans(answer, now) {
  var edges = answer.items.filter(function (item) {
    return item.category === 'candles' || item.category === 'havdalah';
  }).sort(function (a, b) {
    return epoch(a.date) - epoch(b.date);
  });
  var spans = [];
  for (var i = 0; i + 1 < edges.length; i++) {
    if (edges[i].category !== 'candles') continue;
    var end = epoch(edges[i + 1].date);
    if (end > now) spans.push({ start: epoch(edges[i].date), end: end });
  }
  return spans.slice(0, MAX_SPANS);
}

function quietBytes(answer, now) {
  var bytes = [];
  quietSpans(answer, now).forEach(function (span) {
    bytesOf.u32(bytes, span.start);
    bytesOf.u32(bytes, span.end);
  });
  return bytes;
}

module.exports = {
  isoDate: isoDate,
  inIsrael: inIsrael,
  zmanimUrl: zmanimUrl,
  candlesUrl: candlesUrl,
  zmanimBytes: zmanimBytes,
  quietSpans: quietSpans,
  quietBytes: quietBytes
};
