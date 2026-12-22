# Shaon for Pebble Round 2

A port of [Shaon](https://github.com/asam26/shaon) to the Pebble Round 2 (`gabbro`, 260 × 260). It is split into a watchface and separate apps:

| Folder | What it is | State |
| --- | --- | --- |
| `shaon-face/` | The 24-hour watchface | Runs in the Round 2 emulator, not yet tried on a watch |
| `shaon/` | Zmanim, calendar, Omer, moon, letter of the month, weather, steps, stopwatch, utilities, candle lighting buzzes | Runs in the Round 2 emulator, not yet tried on a watch |
| `hitbonenut/` | Prayers, daily prayer buzzes, shiviti, the 22 letters, visualizer, hitbodedut timer, Torah quotes, Mizrach compass | Runs in the Round 2 emulator, not yet tried on a watch |
| `wagon/` | The Folding Road, a game of the Baal Shem Tov's wagon rides | Runs in the Round 2 emulator, not yet tried on a watch |
| `common/` | Code and fonts the apps share | Copied into each app by its build |

## Shaon Face

- **Hebrew:** a halachic dial. The day arc runs from sunrise to sunset and always has 12 hours, and so does the night.
- **English:** a 24-hour clock with noon at the top.
- **The hand** is a yad that goes around once a day. Its shaft is the battery: solid black when full, and emptying toward the center.
- **The digital time** follows the language and moves to whichever half the hand is not in.

The phone looks up two weeks of sunrise and sunset from [Hebcal](https://www.hebcal.com) and the watch keeps them. If the watch goes longer without the phone, it repeats the last day it has. Language and location are set on the watchface's settings page in the Pebble app.

`src/c/dial.c` holds the drawing, `src/c/store.c` what the watch remembers, and `src/pkjs/` the phone side.

## Shaon

- **Up and Down**, or a swipe, change screens. **Select** switches Hebrew and English. On the stopwatch, Select starts and stops, and holding it resets. On the utilities screen it updates now.
- **Omer** appears only during the count. Each week's blocks take the color of its sefirah and deepen from day 1 to day 7.
- **Candle lighting buzzes** come 1 hour, 18 minutes and 3 minutes before, even when Shaon is closed.
- **Weather** is the forecast for the day, with the time it was updated, and the days after it.
- **Utilities** shows whether the phone is connected, the last complete update, the location, the last day with stored times, and the battery. Pebble does not tell apps whether airplane mode is on.
- **Shabbat mode** runs from candle lighting to nightfall, on Shabbat and on holidays with candle lighting. Buzzes and swipes are off, and the steps, the stopwatch and the utilities are hidden.

The Hebrew date, holidays, Omer and molad are worked out on the watch (`common/c/hebrew_calendar.c`). The phone sends two weeks of zmanim and two months of candle lightings from [Hebcal](https://www.hebcal.com), and the weather from [Open-Meteo](https://open-meteo.com). Location, the latest Shema (GRA or MGA), when Kiddush Levana opens, and the units are on Shaon's settings page in the Pebble app.

Each screen is a `src/c/screen_*.c` file. `src/c/model.c` is what the watch remembers, `src/c/reminders.c` sets the buzzes, and `src/c/main.c` ties them together.

## Hitbonenut

- **Opens** on Modeh Ani from dawn to the latest Shema, on the shiviti by day, and on the Shema after nightfall.
- **Up and Down**, or a swipe, change screens. **Select** switches Hebrew and English, or opens the letters, the visualizer or hitbodedut. Holding Select jumps to the compass.
- **Prayer buzzes** come once in each prayer's time, at a new random moment every day, and open Tefillah Ketzarah (Berakhot 29b): Shacharit from sunrise to the latest time for the morning Amidah, Mincha from Mincha Gedolah to sunset, and Maariv from sunset to 9 PM. The last five minutes are left free. The prayer closes itself after five minutes.
- **Hitbodedut** is 10 to 60 minutes with only trees on the screen, then one soft buzz. A prayer buzz that comes meanwhile waits until it is over.
- **The compass** points along the shortest way to Jerusalem, corrected from magnetic to true north with the World Magnetic Model.
- **Shabbat mode** silences the prayer buzzes and swipes and hides hitbodedut.

`src/c/prayer_times.c` picks the moments of the buzzes and `src/c/buzzes.c` sets them on the watch. The texts are in `src/c/screen_prayers.c` and `src/c/quotes.c`, and the patterns are in `src/c/visuals.c`.

## The Folding Road

The Baal Shem Tov rides through one night while the road folds up behind the wagon, after the story of kefitzat haderech in Shivchei HaBesht 198.

- **Select** starts a ride of about a minute. **Up and Down**, or a swipe, steer around trees and snowdrifts and onto the bridges. A bump only slows the horse, and there is no way to lose.
- **Arriving** brings a town and a line from Shivchei HaBesht. There are nine, and none repeats until all have been told.
- Before and after a ride, Up and Down switch Hebrew and English.
- In Shabbat mode the horses rest.

`src/c/ride.c` is the ride without any drawing, `src/c/screens.c` draws it, and the towns and lines are in `src/c/stories.c`. The Hebrew follows the 1815 Kopys edition, which is in the public domain, as [Sefaria](https://www.sefaria.org/Shivchei_HaBesht) has it.

## Offline by day

The watch is meant to be in airplane mode while it is worn. Pebble has no way for an app to switch airplane mode, so it goes on a button: in the watch's Quick Launch settings, give a held button "Toggle Airplane Mode". Turn it off at bedtime and on again in the morning.

- Once a night, at 3 AM unless the settings say otherwise, Shaon and then Hitbonenut open, ask the phone for everything, and close. The watchface asks from 3:10. The Folding Road only needs candle lighting times, so it updates every two weeks. Nights in Shabbat mode are skipped, and so are nights without the phone.
- By day nothing is asked of the phone, unless something is missing, the time zone has changed, new settings were saved, or "update now" was pressed.
- The watch keeps two weeks of times, two months of candle lightings and six days of weather. The buzzes, the compass, the steps and the calendar need no phone.

`common/c/update.c` runs the nightly update.

## Build and test

You need the [Pebble SDK](https://developer.repebble.com) (built with 4.44) and Node. In `shaon-face`, `shaon`, `hitbonenut` or `wagon`:

```sh
npm install
pebble build
test/run.sh                          # checks that need no watch or emulator
pebble install --emulator gabbro     # or: pebble install --phone <address>
```

## Privacy and credits

The English of the weekly Torah quotes was translated from the Hebrew for this project, with Claude.

What the apps send, and to whom, is in [PRIVACY.md](PRIVACY.md). Zmanim, candle lighting times and the weekly portion are provided by [Hebcal](https://www.hebcal.com), and weather data by [Open-Meteo](https://open-meteo.com), both under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

## License

GPL-3.0, like Shaon. The fonts in `common/fonts` are cut-down copies of Frank Ruhl Libre and Liberation Sans, both under the SIL Open Font License 1.1 (`common/fonts/OFL.txt`). The old Hebrew letters in `hitbonenut/src/c/letters.c` are drawn from Noto Sans Phoenician, under the same license. The compass correction comes from the `geomagnetism` package (Apache-2.0).
