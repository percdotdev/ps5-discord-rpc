#pragma once

#include <stdbool.h>

/*
 * What happened to the console's network between two looks at it. Both
 * looks are the console's LAN address, empty when it had none.
 */
typedef enum {
  NETWORK_STEADY,    /* same address as before, or still none */
  NETWORK_CAME_UP,   /* had no address, has one now */
  NETWORK_MOVED,     /* has a different address */
  NETWORK_WENT_DOWN, /* had an address, has none now */
} network_change;

network_change network_change_between(const char *before, const char *after);

/*
 * True if the console was asleep (Rest Mode) during a wait that should have
 * taken expected_ms: one of the clocks moved on far more than that. The
 * wall clock keeps counting while the console sleeps even where the
 * monotonic clock does not.
 */
bool network_change_slept(long long expected_ms, long long monotonic_elapsed_ms,
                          long long wall_elapsed_ms);
