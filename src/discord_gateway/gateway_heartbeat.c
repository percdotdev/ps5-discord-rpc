#include "discord_gateway/gateway_heartbeat.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "clock/clock.h"
#include "discord_gateway/gateway_payload.h"
#include "journal/journal.h"
#include "websocket/websocket_frame.h"

#define STOP_CHECK_INTERVAL_MS 200

struct gateway_heartbeat {
  tls_stream *stream;
  long long interval_ms;
  pthread_t thread;
  atomic_bool stopping;
  atomic_bool acknowledged;
  atomic_bool has_sequence;
  atomic_llong sequence;
};

/* Sleeps for duration_ms. Returns false if asked to stop meanwhile. */
static bool sleep_unless_stopped(gateway_heartbeat *heartbeat,
                                 long long duration_ms) {
  long long deadline = clock_monotonic_ms() + duration_ms;

  while (!atomic_load(&heartbeat->stopping)) {
    long long remaining = deadline - clock_monotonic_ms();
    if (remaining <= 0) {
      return true;
    }
    clock_sleep_ms(remaining < STOP_CHECK_INTERVAL_MS ? remaining
                                                      : STOP_CHECK_INTERVAL_MS);
  }
  return false;
}

static long long jittered(long long interval_ms) {
  return (long long)arc4random_uniform((uint32_t)interval_ms);
}

static void *heartbeat_loop(void *context) {
  gateway_heartbeat *heartbeat = context;
  long long wait_ms = jittered(heartbeat->interval_ms);

  while (sleep_unless_stopped(heartbeat, wait_ms)) {
    if (!atomic_exchange(&heartbeat->acknowledged, false)) {
      journal_error("gateway: heartbeat was not acknowledged, reconnecting");
      tls_stream_interrupt(heartbeat->stream);
      break;
    }
    if (gateway_heartbeat_send_now(heartbeat) != 0) {
      tls_stream_interrupt(heartbeat->stream);
      break;
    }
    wait_ms = heartbeat->interval_ms;
  }
  return NULL;
}

gateway_heartbeat *gateway_heartbeat_start(tls_stream *stream,
                                           long long interval_ms) {
  gateway_heartbeat *heartbeat = calloc(1, sizeof(*heartbeat));
  if (!heartbeat) {
    return NULL;
  }

  heartbeat->stream = stream;
  heartbeat->interval_ms = interval_ms;
  atomic_init(&heartbeat->stopping, false);
  atomic_init(&heartbeat->acknowledged, true);
  atomic_init(&heartbeat->has_sequence, false);
  atomic_init(&heartbeat->sequence, 0);

  if (pthread_create(&heartbeat->thread, NULL, heartbeat_loop, heartbeat) !=
      0) {
    free(heartbeat);
    return NULL;
  }
  return heartbeat;
}

void gateway_heartbeat_note_sequence(gateway_heartbeat *heartbeat,
                                     long long sequence) {
  atomic_store(&heartbeat->sequence, sequence);
  atomic_store(&heartbeat->has_sequence, true);
}

void gateway_heartbeat_note_ack(gateway_heartbeat *heartbeat) {
  atomic_store(&heartbeat->acknowledged, true);
}

int gateway_heartbeat_send_now(gateway_heartbeat *heartbeat) {
  char payload[64];
  gateway_payload_heartbeat(payload, sizeof(payload),
                            atomic_load(&heartbeat->has_sequence),
                            atomic_load(&heartbeat->sequence));
  return websocket_frame_send_text(heartbeat->stream, payload);
}

void gateway_heartbeat_stop(gateway_heartbeat *heartbeat) {
  if (!heartbeat) {
    return;
  }
  atomic_store(&heartbeat->stopping, true);
  pthread_join(heartbeat->thread, NULL);
  free(heartbeat);
}
