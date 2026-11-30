#include "clock/clock.h"

#include <time.h>

static long long to_ms(struct timespec time) {
  return (long long)time.tv_sec * 1000 + time.tv_nsec / 1000000;
}

long long clock_monotonic_ms(void) {
  struct timespec now = {0};
  clock_gettime(CLOCK_MONOTONIC, &now);
  return to_ms(now);
}

long long clock_unix_ms(void) {
  struct timespec now = {0};
  clock_gettime(CLOCK_REALTIME, &now);
  return to_ms(now);
}

void clock_sleep_ms(long long duration_ms) {
  struct timespec duration = {
      .tv_sec = (time_t)(duration_ms / 1000),
      .tv_nsec = (long)(duration_ms % 1000) * 1000000,
  };
  nanosleep(&duration, NULL);
}
