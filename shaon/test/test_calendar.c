// Compares the watch's Hebrew calendar with a table made by @hebcal/core: the
// first day and the molad of every month from 5784 to 5834.
#include "hebrew_calendar.h"

#include <stdio.h>
#include <string.h>

static int s_failures;

#define CHECK(condition)                                    \
  do {                                                      \
    if (!(condition)) {                                     \
      printf("line %d failed: %s\n", __LINE__, #condition); \
      s_failures++;                                         \
    }                                                       \
  } while (0)

static void check_table(const char *path) {
  FILE *table = fopen(path, "r");
  CHECK(table != NULL);
  if (!table) return;
  int day_number, year, month, rows = 0;
  long long molad;
  while (fscanf(table, "%d %d %d %lld", &day_number, &year, &month, &molad) == 4) {
    const HebrewDate first = hebrew_date(day_number);
    CHECK(first.year == year && first.month == month && first.day == 1);
    CHECK(hebrew_day_number(first) == day_number);
    const HebrewDate eve = hebrew_date(day_number - 1);
    CHECK(eve.day == hebrew_month_length(eve.year, eve.month));
    const long long difference = (long long)hebrew_molad(year, month) - molad;
    CHECK(difference >= -1 && difference <= 1);
    rows++;
  }
  CHECK(rows > 600);
  fclose(table);
}

static void check_holidays(void) {
  const int32_t today = civil_day_number(2026, 12, 22);
  CHECK(weekday_of(today) == 2);
  Holiday holiday = next_holiday(today, false);
  CHECK(strcmp(holiday.english, "Tu BiShvat") == 0 && holiday.day_number == civil_day_number(2027, 1, 23));

  // A leap year keeps Purim in Adar II.
  holiday = next_holiday(civil_day_number(2027, 2, 1), false);
  CHECK(strcmp(holiday.english, "Purim") == 0 && holiday.day_number == civil_day_number(2027, 3, 23));

  // 9 Av 5785 was a Sunday. In 5782 it was Shabbat, so the fast moved a day.
  CHECK(next_holiday(civil_day_number(2022, 7, 1), false).day_number == civil_day_number(2022, 8, 7));

  // Simchat Torah is its own day only outside Israel.
  const int32_t simchat_torah = civil_day_number(2026, 10, 4);
  CHECK(holiday_on(simchat_torah, false, &holiday) && strcmp(holiday.english, "Simchat Torah") == 0);
  CHECK(!holiday_on(simchat_torah, true, &holiday));
}

static void check_omer(void) {
  CHECK(omer_day(civil_day_number(2027, 4, 22)) == 0);
  CHECK(omer_day(civil_day_number(2027, 4, 23)) == 1);
  CHECK(omer_day(civil_day_number(2027, 5, 24)) == 32);
  CHECK(omer_day(civil_day_number(2027, 6, 10)) == 49);
  CHECK(omer_day(civil_day_number(2027, 6, 11)) == 0);
}

int main(int count, char **arguments) {
  if (count == 2) check_table(arguments[1]);
  check_holidays();
  check_omer();
  if (count != 2 || s_failures) {
    printf("%d calendar checks failed\n", s_failures);
    return 1;
  }
  printf("All calendar checks passed\n");
  return 0;
}
