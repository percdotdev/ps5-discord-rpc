#include "discord_gateway/gateway_session.h"

#include <stdlib.h>

#include "clock/clock.h"
#include "discord_gateway/gateway_event.h"
#include "discord_gateway/gateway_payload.h"
#include "discord_gateway/gateway_session_state.h"
#include "journal/journal.h"
#include "websocket/websocket_frame.h"
#include "websocket/websocket_handshake.h"
#include "websocket/websocket_message.h"

#define GATEWAY_HOST "gateway.discord.gg"
#define GATEWAY_PORT "443"
#define GATEWAY_PATH "/?v=10&encoding=json"
#define HELLO_TIMEOUT_MS 15000
#define CLOCK_SKEW_TOLERANCE_MS 3000
#define NORMAL_CLOSURE "\x03\xE8" /* close code 1000 */

/* Waits for OP 10 and returns the heartbeat interval, or -1. */
static long long receive_hello(tls_stream *stream) {
  websocket_message message;
  gateway_event event;

  if (websocket_message_receive(stream, &message, HELLO_TIMEOUT_MS) !=
          WEBSOCKET_RECEIVE_MESSAGE ||
      !gateway_event_parse(&message, &event) ||
      event.opcode != GATEWAY_OP_HELLO || event.heartbeat_interval_ms <= 0) {
    journal_error("gateway: did not receive a valid Hello");
    return -1;
  }
  return event.heartbeat_interval_ms;
}

/*
 * Discord counts "time played" from the start time against its own clock.
 * Consoles that never sign in to PSN often have a clock that is minutes or
 * hours off, which would freeze the timer at 0:00 or inflate it. Measuring
 * the difference at connect time and shifting start times by it fixes that.
 */
static void measure_clock_skew(gateway_session *session,
                               long long discord_time_ms) {
  if (discord_time_ms == 0) {
    return; /* Discord did not report its time; trust the console */
  }

  long long skew_ms = discord_time_ms - clock_unix_ms();
  long long size_ms = skew_ms < 0 ? -skew_ms : skew_ms;
  if (size_ms < CLOCK_SKEW_TOLERANCE_MS) {
    return;
  }

  session->clock_skew_ms = skew_ms;
  journal_info("gateway: console clock is %lld s %s Discord's, "
               "correcting the timer",
               size_ms / 1000, skew_ms < 0 ? "ahead of" : "behind");
}

/* The presence as Discord should receive it, in Discord's time. */
static presence in_discord_time(const gateway_session *session,
                                const presence *shown) {
  presence adjusted = *shown;
  adjusted.started_at_ms += session->clock_skew_ms;
  return adjusted;
}

static int identify(gateway_session *session, const char *token,
                    const presence *shown) {
  char payload[GATEWAY_PAYLOAD_CAPACITY];
  presence adjusted = in_discord_time(session, shown);

  if (!gateway_payload_identify(payload, sizeof(payload), token, &adjusted)) {
    return -1;
  }
  return websocket_frame_send_text(session->stream, payload);
}

gateway_session *gateway_session_open(const char *token,
                                      const presence *shown) {
  gateway_session *session = calloc(1, sizeof(*session));
  if (!session) {
    return NULL;
  }

  long long discord_time_ms = 0;
  session->stream =
      tls_stream_connect(GATEWAY_HOST, GATEWAY_PORT, DNS_SYSTEM_ONLY);
  if (!session->stream ||
      websocket_handshake(session->stream, GATEWAY_HOST, GATEWAY_PATH,
                          &discord_time_ms) != 0) {
    gateway_session_close(session);
    return NULL;
  }
  measure_clock_skew(session, discord_time_ms);

  long long heartbeat_interval_ms = receive_hello(session->stream);
  if (heartbeat_interval_ms > 0) {
    session->heartbeat =
        gateway_heartbeat_start(session->stream, heartbeat_interval_ms);
  }
  if (!session->heartbeat || identify(session, token, shown) != 0) {
    gateway_session_close(session);
    return NULL;
  }

  journal_info("gateway: connected, heartbeat every %lld ms",
               heartbeat_interval_ms);
  return session;
}

bool gateway_session_is_ready(const gateway_session *session) {
  return session->ready;
}

int gateway_session_show(gateway_session *session, const presence *shown) {
  char payload[GATEWAY_PAYLOAD_CAPACITY];
  presence adjusted = in_discord_time(session, shown);

  if (!gateway_payload_presence(payload, sizeof(payload), &adjusted)) {
    return -1;
  }
  return websocket_frame_send_text(session->stream, payload);
}

void gateway_session_close(gateway_session *session) {
  if (!session) {
    return;
  }

  gateway_heartbeat_stop(session->heartbeat);
  if (session->stream) {
    websocket_frame_send(session->stream, WEBSOCKET_CLOSE, NORMAL_CLOSURE, 2);
    tls_stream_close(session->stream);
  }
  free(session);
}
