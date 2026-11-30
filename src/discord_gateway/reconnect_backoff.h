#pragma once

/*
 * Exponential reconnect delay: 2s, 4s, 8s ... capped at 60s.
 * Zero-initialise before first use.
 */
typedef struct {
  int failures;
} reconnect_backoff;

/* Returns how long to wait before the next attempt, in seconds. */
int reconnect_backoff_next_delay_sec(reconnect_backoff *backoff);

/* Call once a connection has proven healthy. */
void reconnect_backoff_reset(reconnect_backoff *backoff);
