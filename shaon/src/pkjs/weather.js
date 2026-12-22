// Turns Open-Meteo's answer into the byte array the watch stores. No network or
// Pebble calls here.

var bytesOf = require('./common/bytes');

var FORECAST_DAYS = 6;
var SKY = { clear: 0, cloud: 1, rain: 2, snow: 3 };

// `units` is 'us' or 'metric'.
function weatherUrl(place, units) {
  return 'https://api.open-meteo.com/v1/forecast?latitude=' + place.latitude + '&longitude=' + place.longitude +
    '&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max,wind_speed_10m_max,' +
    'wind_direction_10m_dominant&forecast_days=' + FORECAST_DAYS +
    '&timezone=' + encodeURIComponent(place.tzid) +
    (units === 'metric' ? '' : '&temperature_unit=fahrenheit&wind_speed_unit=mph');
}

// Weather codes from the World Meteorological Organization.
function skyFor(code) {
  if (code <= 1) return SKY.clear;
  if (code <= 48) return SKY.cloud;
  if ((code >= 71 && code <= 77) || code === 85 || code === 86) return SKY.snow;
  return SKY.rain;
}

// The time, then for each day from today its sky, high, low, chance of rain, wind
// speed and wind direction.
function weatherBytes(answer, now) {
  var daily = answer.daily;
  var bytes = [];
  bytesOf.u32(bytes, now);
  for (var i = 0; i < FORECAST_DAYS; i++) {
    bytes.push(skyFor(daily.weather_code[i]));
    bytesOf.u16(bytes, Math.round(daily.temperature_2m_max[i]));
    bytesOf.u16(bytes, Math.round(daily.temperature_2m_min[i]));
    bytes.push(Math.round(daily.precipitation_probability_max[i] || 0));
    bytes.push(Math.min(255, Math.round(daily.wind_speed_10m_max[i])));
    bytes.push(Math.round(daily.wind_direction_10m_dominant[i] / 45) % 8);
  }
  return bytes;
}

module.exports = { weatherUrl: weatherUrl, weatherBytes: weatherBytes };
