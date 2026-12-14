#include "check.h"
#include "network_watch/network_change.h"

static void test_network_change_between(void) {
  CHECK(network_change_between("", "") == NETWORK_STEADY);
  CHECK(network_change_between("192.168.1.50", "192.168.1.50") ==
        NETWORK_STEADY);
  CHECK(network_change_between("", "192.168.1.50") == NETWORK_CAME_UP);
  CHECK(network_change_between("192.168.1.50", "") == NETWORK_WENT_DOWN);
  CHECK(network_change_between("192.168.1.50", "192.168.1.51") ==
        NETWORK_MOVED);
}

static void test_network_change_slept(void) {
  /* An ordinary tick, and a slow one on a busy console. */
  CHECK(!network_change_slept(500, 500, 500));
  CHECK(!network_change_slept(500, 4000, 4100));
  /* Rest Mode: the monotonic clock may or may not keep counting. */
  CHECK(network_change_slept(500, 600, 3600000));
  CHECK(network_change_slept(500, 3600000, 3600000));
}

void test_network_watch(void) {
  test_network_change_between();
  test_network_change_slept();
}
