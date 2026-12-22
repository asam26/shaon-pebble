#include "hebrew_calendar.h"

// Day number of 1 Tishrei of year 1, less one day.
#define HEBREW_EPOCH (-1373428)
#define UNIX_EPOCH_DAY 719163

// An hour has 1080 parts. A lunar month is 29 days, 12 hours and 793 parts.
#define PARTS_PER_HOUR 1080
#define PARTS_PER_DAY (24 * PARTS_PER_HOUR)
#define PARTS_PER_MONTH (29 * PARTS_PER_DAY + 12 * PARTS_PER_HOUR + 793)
#define FIRST_MOLAD_PARTS (5 * PARTS_PER_HOUR + 204)
// The molad is given in Jerusalem's own mean time, ahead of UTC.
#define JERUSALEM_OFFSET_SECONDS (2 * 3600 + 20 * 60 + 56)

int32_t civil_day_number(int year, int month, int day) {
  const int before = year - 1;
  int32_t days = 365 * before + before / 4 - before / 100 + before / 400 + (367 * month - 362) / 12 + day;
  if (month > 2) {
    const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    days -= leap ? 1 : 2;
  }
  return days;
}

int weekday_of(int32_t day_number) { return (int)(((day_number % 7) + 7) % 7); }

bool hebrew_leap_year(int year) { return (7 * year + 1) % 19 < 7; }

// Months from the start of the count to Tishrei of `year`.
static int32_t prv_months_before(int year) { return (235 * year - 234) / 19; }

// Days from the start of the count to 1 Tishrei, before the last correction.
static int32_t prv_elapsed_days(int year) {
  const int32_t months = prv_months_before(year);
  const int64_t parts = FIRST_MOLAD_PARTS + (int64_t)months * PARTS_PER_MONTH;
  const int32_t day = (int32_t)(parts / PARTS_PER_DAY) + 1;
  const int32_t part_of_day = (int32_t)(parts % PARTS_PER_DAY);
  const int weekday = day % 7;

  // Rosh Hashanah waits a day for a late molad, and for two rarer cases that
  // would make a year too long or too short.
  const bool late = part_of_day >= 18 * PARTS_PER_HOUR ||
                    (weekday == 2 && part_of_day >= 9 * PARTS_PER_HOUR + 204 && !hebrew_leap_year(year)) ||
                    (weekday == 1 && part_of_day >= 15 * PARTS_PER_HOUR + 589 && hebrew_leap_year(year - 1));
  const int32_t moved = day + (late ? 1 : 0);
  // It never falls on Sunday, Wednesday or Friday.
  const int moved_weekday = moved % 7;
  return moved_weekday == 0 || moved_weekday == 3 || moved_weekday == 5 ? moved + 1 : moved;
}

static int prv_year_length(int year) { return (int)(prv_elapsed_days(year + 1) - prv_elapsed_days(year)); }

int hebrew_month_length(int year, int month) {
  switch (month) {
    case IYAR:
    case TAMMUZ:
    case ELUL:
    case TEVET:
    case ADAR_II:
      return 29;
    case ADAR:
      return hebrew_leap_year(year) ? 30 : 29;
    case CHESHVAN:
      return prv_year_length(year) % 10 == 5 ? 30 : 29;
    case KISLEV:
      return prv_year_length(year) % 10 == 3 ? 29 : 30;
    default:
      return 30;
  }
}

HebrewDate hebrew_next_month(HebrewDate date) {
  const int last = hebrew_leap_year(date.year) ? ADAR_II : ADAR;
  if (date.month == ELUL) return (HebrewDate){date.year + 1, TISHREI, 1};
  return (HebrewDate){date.year, date.month == last ? NISAN : date.month + 1, 1};
}

int32_t hebrew_day_number(HebrewDate date) {
  int32_t days = HEBREW_EPOCH + prv_elapsed_days(date.year) + date.day - 1;
  for (HebrewDate at = {date.year, TISHREI, 1}; at.month != date.month; at = hebrew_next_month(at)) {
    days += hebrew_month_length(at.year, at.month);
  }
  return days;
}

HebrewDate hebrew_date(int32_t day_number) {
  int year = (int)((day_number - HEBREW_EPOCH) / 366) + 1;
  while (hebrew_day_number((HebrewDate){year + 1, TISHREI, 1}) <= day_number) year++;

  HebrewDate date = {year, TISHREI, 1};
  int32_t left = day_number - hebrew_day_number(date);
  while (left >= hebrew_month_length(date.year, date.month)) {
    left -= hebrew_month_length(date.year, date.month);
    date = hebrew_next_month(date);
  }
  date.day = (int)left + 1;
  return date;
}

time_t hebrew_molad(int year, int month) {
  int32_t months = prv_months_before(year);
  for (HebrewDate at = {year, TISHREI, 1}; at.month != month; at = hebrew_next_month(at)) months++;
  const int64_t parts = FIRST_MOLAD_PARTS + (int64_t)months * PARTS_PER_MONTH;
  // The Hebrew day opens at six in the evening of the day before.
  const int64_t days = HEBREW_EPOCH + 1 + parts / PARTS_PER_DAY - UNIX_EPOCH_DAY;
  return (time_t)(days * 86400 - 6 * 3600 + parts % PARTS_PER_DAY * 10 / 3 - JERUSALEM_OFFSET_SECONDS);
}

int omer_day(int32_t day_number) {
  const HebrewDate today = hebrew_date(day_number);
  const int32_t day = day_number - hebrew_day_number((HebrewDate){today.year, NISAN, 16}) + 1;
  return day >= 1 && day <= 49 ? (int)day : 0;
}

typedef struct {
  const char *english;
  const char *hebrew;
  uint8_t month;
  uint8_t day;
  uint8_t days;
  uint8_t days_in_israel;  // 0 when Israel does not keep it as a day of its own
  bool fast;
} HolidayRule;

// In the order they fall in a year. Purim's month is the last Adar.
static const HolidayRule HOLIDAYS[] = {
    {"Rosh Hashanah", "ראש השנה", TISHREI, 1, 2, 2, false},
    {"Yom Kippur", "יום כיפור", TISHREI, 10, 1, 1, false},
    {"Sukkot", "סוכות", TISHREI, 15, 7, 7, false},
    {"Shemini Atzeret", "שמיני עצרת", TISHREI, 22, 1, 1, false},
    {"Simchat Torah", "שמחת תורה", TISHREI, 23, 1, 0, false},
    {"Chanukah", "חנוכה", KISLEV, 25, 8, 8, false},
    {"Tu BiShvat", "ט״ו בשבט", SHEVAT, 15, 1, 1, false},
    {"Purim", "פורים", ADAR, 14, 1, 1, false},
    {"Pesach", "פסח", NISAN, 15, 8, 7, false},
    {"Lag BaOmer", "ל״ג בעומר", IYAR, 18, 1, 1, false},
    {"Shavuot", "שבועות", SIVAN, 6, 2, 1, false},
    {"Tisha B'Av", "תשעה באב", AV, 9, 1, 1, true},
};
#define HOLIDAY_COUNT (sizeof(HOLIDAYS) / sizeof(HOLIDAYS[0]))

static Holiday prv_holiday(const HolidayRule *rule, int year) {
  const int month = rule->month == ADAR && hebrew_leap_year(year) ? ADAR_II : rule->month;
  int32_t day_number = hebrew_day_number((HebrewDate){year, month, rule->day});
  if (rule->fast && weekday_of(day_number) == 6) day_number++;  // put off until after Shabbat
  return (Holiday){rule->english, rule->hebrew, rule->fast, day_number};
}

Holiday next_holiday(int32_t day_number, bool israel) {
  const int year = hebrew_date(day_number).year;
  for (size_t i = 0; i < HOLIDAY_COUNT; i++) {
    if (israel && HOLIDAYS[i].days_in_israel == 0) continue;
    const Holiday holiday = prv_holiday(&HOLIDAYS[i], year);
    if (holiday.day_number > day_number) return holiday;
  }
  return prv_holiday(&HOLIDAYS[0], year + 1);
}

bool holiday_on(int32_t day_number, bool israel, Holiday *holiday) {
  const int year = hebrew_date(day_number).year;
  for (size_t i = 0; i < HOLIDAY_COUNT; i++) {
    const int days = israel ? HOLIDAYS[i].days_in_israel : HOLIDAYS[i].days;
    *holiday = prv_holiday(&HOLIDAYS[i], year);
    if (day_number >= holiday->day_number && day_number < holiday->day_number + days) return true;
  }
  return false;
}
