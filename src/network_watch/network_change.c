#include "network_watch/network_change.h"

#include <string.h>

/* Longer than any hiccup of a busy console, shorter than a nap. */
#define SLEEP_THRESHOLD_MS 15000

network_change network_change_between(const char *before, const char *after) {
  bool had_address = before[0] != '\0';
  bool has_address = after[0] != '\0';

  if (!had_address && has_address) {
    return NETWORK_CAME_UP;
  }
  if (had_address && !has_address) {
    return NETWORK_WENT_DOWN;
  }
  if (had_address && strcmp(before, after) != 0) {
    return NETWORK_MOVED;
  }
  return NETWORK_STEADY;
}

bool network_change_slept(long long expected_ms, long long monotonic_elapsed_ms,
                          long long wall_elapsed_ms) {
  long long elapsed = monotonic_elapsed_ms > wall_elapsed_ms
                          ? monotonic_elapsed_ms
                          : wall_elapsed_ms;
  return elapsed - expected_ms > SLEEP_THRESHOLD_MS;
}
