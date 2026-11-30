#include "discord_gateway/reconnect_backoff.h"

#define FIRST_DELAY_SEC 2
#define MAX_DELAY_SEC 60

int reconnect_backoff_next_delay_sec(reconnect_backoff *backoff) {
  int delay = FIRST_DELAY_SEC;

  for (int i = 0; i < backoff->failures && delay < MAX_DELAY_SEC; i++) {
    delay *= 2;
  }
  backoff->failures++;

  return delay < MAX_DELAY_SEC ? delay : MAX_DELAY_SEC;
}

void reconnect_backoff_reset(reconnect_backoff *backoff) {
  backoff->failures = 0;
}
