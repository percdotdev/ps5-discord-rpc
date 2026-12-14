#include "network_watch/network_watch.h"

#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <string.h>

#include "clock/clock.h"
#include "journal/journal.h"
#include "network_watch/network_address.h"
#include "network_watch/network_change.h"

#define TICK_MS 500
#define ADDRESS_CHECK_TICKS 4 /* every 2 s */

static atomic_uint generation;
static atomic_bool is_up = true;
static volatile sig_atomic_t woke_up;

/* The system sends SIGCONT to running payloads when the console wakes. */
static void on_continue(int signal_number) {
  (void)signal_number;
  woke_up = 1;
}

static void bump(const char *reason) {
  atomic_fetch_add(&generation, 1);
  journal_info("network: %s", reason);
}

static void look_at_address(char current[NETWORK_ADDRESS_SIZE]) {
  char latest[NETWORK_ADDRESS_SIZE];
  if (!network_address_read(latest)) {
    return; /* cannot tell; keep what we knew */
  }

  switch (network_change_between(current, latest)) {
    case NETWORK_CAME_UP:
      journal_info("network: the console is back online at %s", latest);
      bump("reconnecting everything");
      break;
    case NETWORK_MOVED:
      journal_info("network: the console moved from %s to %s", current,
                   latest);
      bump("reconnecting everything");
      break;
    case NETWORK_WENT_DOWN:
      bump("the console lost its network address");
      break;
    case NETWORK_STEADY:
      return;
  }
  strcpy(current, latest);
  atomic_store(&is_up, latest[0] != '\0');
}

static void *watch_forever(void *context) {
  (void)context;
  char address[NETWORK_ADDRESS_SIZE] = "";
  if (network_address_read(address)) {
    atomic_store(&is_up, address[0] != '\0');
  }

  for (unsigned tick = 1;; tick++) {
    long long monotonic_before = clock_monotonic_ms();
    long long wall_before = clock_unix_ms();
    clock_sleep_ms(TICK_MS);

    bool slept = network_change_slept(TICK_MS,
                                      clock_monotonic_ms() - monotonic_before,
                                      clock_unix_ms() - wall_before);
    if (woke_up || slept) {
      woke_up = 0;
      bump("the console woke from Rest Mode, reconnecting everything");
      tick = 0; /* look at the address on the next tick, once it settles */
      continue;
    }
    if (tick % ADDRESS_CHECK_TICKS == 0) {
      look_at_address(address);
    }
  }
  return NULL;
}

void network_watch_start(void) {
  pthread_t thread;
  signal(SIGCONT, on_continue);
  if (pthread_create(&thread, NULL, watch_forever, NULL) == 0) {
    pthread_detach(thread);
  } else {
    journal_error("network: cannot start watching the network");
  }
}

unsigned network_watch_generation(void) {
  return atomic_load(&generation);
}

bool network_watch_is_up(void) {
  return atomic_load(&is_up);
}
