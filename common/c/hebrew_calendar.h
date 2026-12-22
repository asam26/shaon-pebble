#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

// The Hebrew calendar, worked out on the watch. No Pebble calls here, so it also
// builds and runs on a computer (see shaon/test/).
//
// A "day number" counts days, with 1 on 1 January of year 1. Months are numbered
// from Nisan. In a leap year Adar I is 12 and Adar II is 13.

enum {
  NISAN = 1, IYAR, SIVAN, TAMMUZ, AV, ELUL, TISHREI, CHESHVAN, KISLEV, TEVET, SHEVAT, ADAR, ADAR_II
};

typedef struct {
  int year;
  int month;
  int day;
} HebrewDate;

int32_t civil_day_number(int year, int month, int day);

// 0 for Sunday to 6 for Shabbat.
int weekday_of(int32_t day_number);

bool hebrew_leap_year(int year);
int hebrew_month_length(int year, int month);
int32_t hebrew_day_number(HebrewDate date);
HebrewDate hebrew_date(int32_t day_number);

// The month after this one, on its first day.
HebrewDate hebrew_next_month(HebrewDate date);

// The average new moon that opens the month.
time_t hebrew_molad(int year, int month);

// Day of the Omer, 1 to 49, or 0 outside the count.
int omer_day(int32_t day_number);

typedef struct {
  const char *english;
  const char *hebrew;
  bool fast;
  int32_t day_number;
} Holiday;

// The first holiday that starts after `day_number`.
Holiday next_holiday(int32_t day_number, bool israel);

// The holiday that `day_number` belongs to, for naming a candle lighting. Returns
// false on days without one.
bool holiday_on(int32_t day_number, bool israel, Holiday *holiday);
