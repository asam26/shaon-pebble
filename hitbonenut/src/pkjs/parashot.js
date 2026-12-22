// Turns Hebcal's weekly Torah portions into the bytes the watch stores. No network
// or Pebble calls here.

var bytesOf = require('./common/bytes');

var MAX_WEEKS = 10;
var DOUBLED_FLAG = 128;
var DAY_MS = 24 * 60 * 60 * 1000;

// Hebcal's spellings, in the order of QUOTES in src/c/quotes.c.
var NAMES = [
  'Bereshit', 'Noach', 'Lech-Lecha', 'Vayera', 'Chayei Sara', 'Toldot', 'Vayetzei', 'Vayishlach', 'Vayeshev',
  'Miketz', 'Vayigash', 'Vayechi', 'Shemot', 'Vaera', 'Bo', 'Beshalach', 'Yitro', 'Mishpatim', 'Terumah',
  'Tetzaveh', 'Ki Tisa', 'Vayakhel', 'Pekudei', 'Vayikra', 'Tzav', 'Shmini', 'Tazria', 'Metzora', 'Achrei Mot',
  'Kedoshim', 'Emor', 'Behar', 'Bechukotai', 'Bamidbar', 'Nasso', 'Beha\'alotcha', 'Sh\'lach', 'Korach', 'Chukat',
  'Balak', 'Pinchas', 'Matot', 'Masei', 'Devarim', 'Vaetchanan', 'Eikev', 'Re\'eh', 'Shoftim', 'Ki Teitzei',
  'Ki Tavo', 'Nitzavim', 'Vayeilech', 'Ha\'azinu', 'Vezot Haberakhah'
].map(simplify);

function simplify(name) {
  return name.toLowerCase().replace(/[^a-z]/g, '');
}

// The portion's number, with a flag when it is read together with the next one.
// Returns -1 for a name it does not know.
function parashaCode(title) {
  var name = simplify(title.replace(/^Parashat /, ''));
  var single = NAMES.indexOf(name);
  if (single >= 0) return single;
  for (var i = 0; i + 1 < NAMES.length; i++) {
    if (NAMES[i] + NAMES[i + 1] === name) return i + DOUBLED_FLAG;
  }
  return -1;
}

function parashotBytes(answer, today) {
  var bytes = [];
  answer.items.filter(function (item) {
    return item.category === 'parashat' && item.date >= today;
  }).slice(0, MAX_WEEKS).forEach(function (item) {
    var code = parashaCode(item.title);
    if (code < 0) {
      console.log('Unknown parasha: ' + item.title);
      return;
    }
    bytesOf.u16(bytes, Date.parse(item.date + 'T00:00:00Z') / DAY_MS);
    bytes.push(code);
  });
  return bytes;
}

module.exports = { parashaCode: parashaCode, parashotBytes: parashotBytes };
