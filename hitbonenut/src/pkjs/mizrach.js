// The direction of Jerusalem and of magnetic north from a place, in tenths of a
// degree clockwise from true north. No network or Pebble calls here.

var geomagnetism = require('geomagnetism');
var bytesOf = require('./common/bytes');

// The Temple Mount.
var JERUSALEM = { latitude: 31.778, longitude: 35.2354 };

function radians(degrees) {
  return degrees * Math.PI / 180;
}

// Along a great circle, the shortest way there.
function jerusalemBearing(latitude, longitude) {
  var from = radians(latitude);
  var to = radians(JERUSALEM.latitude);
  var east = radians(JERUSALEM.longitude - longitude);
  var y = Math.sin(east) * Math.cos(to);
  var x = Math.cos(from) * Math.sin(to) - Math.sin(from) * Math.cos(to) * Math.cos(east);
  return (Math.atan2(y, x) * 180 / Math.PI + 360) % 360;
}

// From the World Magnetic Model, positive when magnetic north lies to the east.
function declination(latitude, longitude, date) {
  return geomagnetism.model(date, { allowOutOfBoundsModel: true }).point([latitude, longitude]).decl;
}

function mizrachBytes(latitude, longitude, date) {
  var bytes = [];
  bytesOf.u16(bytes, Math.round(jerusalemBearing(latitude, longitude) * 10));
  bytesOf.u16(bytes, Math.round(declination(latitude, longitude, date) * 10));
  return bytes;
}

module.exports = { mizrachBytes: mizrachBytes };
