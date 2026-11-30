#include "http_client/http_date.h"

#include <stdio.h>
#include <string.h>

#define MONTH_NAMES "JanFebMarAprMayJunJulAugSepOctNovDec"

/* Days from 1970-01-01 to the given civil date (proleptic Gregorian). */
static long long days_since_epoch(int year, int month, int day) {
  year -= month <= 2;
  long long era = (year >= 0 ? year : year - 399) / 400;
  int year_of_era = (int)(year - era * 400);
  int day_of_year = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
  int day_of_era =
      year_of_era * 365 + year_of_era / 4 - year_of_era / 100 + day_of_year;
  return era * 146097 + day_of_era - 719468;
}

bool http_date_parse(const char *text, long long *unix_ms) {
  char month_name[4] = "";
  int day, year, hour, minute, second;

  /* Skip the weekday; everything after the comma is what matters. */
  const char *comma = strchr(text, ',');
  if (!comma || sscanf(comma + 1, " %d %3s %d %d:%d:%d", &day, month_name,
                       &year, &hour, &minute, &second) != 6) {
    return false;
  }

  const char *found = strstr(MONTH_NAMES, month_name);
  if (strlen(month_name) != 3 || !found || (found - MONTH_NAMES) % 3 != 0) {
    return false;
  }
  int month = (int)(found - MONTH_NAMES) / 3 + 1;

  if (day < 1 || day > 31 || year < 1970 || hour > 23 || minute > 59 ||
      second > 60) {
    return false;
  }

  long long seconds = days_since_epoch(year, month, day) * 86400LL +
                      hour * 3600 + minute * 60 + second;
  *unix_ms = seconds * 1000;
  return true;
}
