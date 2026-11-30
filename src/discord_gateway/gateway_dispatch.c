/* Incoming half of a gateway session: reacts to what Discord sends. */
#include <string.h>

#include "discord_gateway/gateway_event.h"
#include "discord_gateway/gateway_session.h"
#include "discord_gateway/gateway_session_state.h"
#include "journal/journal.h"
#include "websocket/websocket_message.h"

/* Close codes that mean "this token or configuration will never work". */
static bool close_code_is_final(int close_code) {
  switch (close_code) {
    case 4004: /* authentication failed */
    case 4010: /* invalid shard */
    case 4011: /* sharding required */
    case 4012: /* invalid API version */
    case 4013: /* invalid intents */
    case 4014: /* disallowed intents */
      return true;
    default:
      return false;
  }
}

static gateway_status handle_dispatch(gateway_session *session,
                                      const gateway_event *event) {
  if (strcmp(event->type, "READY") == 0) {
    session->ready = true;
    journal_info("gateway: logged in to Discord");
  }
  return GATEWAY_ALIVE;
}

static gateway_status handle_event(gateway_session *session,
                                   const gateway_event *event) {
  if (event->has_sequence) {
    gateway_heartbeat_note_sequence(session->heartbeat, event->sequence);
  }

  switch (event->opcode) {
    case GATEWAY_OP_DISPATCH:
      return handle_dispatch(session, event);

    case GATEWAY_OP_HEARTBEAT:
      return gateway_heartbeat_send_now(session->heartbeat) == 0
                 ? GATEWAY_ALIVE
                 : GATEWAY_DISCONNECTED;

    case GATEWAY_OP_HEARTBEAT_ACK:
      gateway_heartbeat_note_ack(session->heartbeat);
      return GATEWAY_ALIVE;

    case GATEWAY_OP_RECONNECT:
      journal_info("gateway: Discord asked for a reconnect");
      return GATEWAY_DISCONNECTED;

    case GATEWAY_OP_INVALID_SESSION:
      journal_error("gateway: session was invalidated");
      return GATEWAY_DISCONNECTED;

    default:
      return GATEWAY_ALIVE;
  }
}

gateway_status gateway_session_process(gateway_session *session,
                                       int timeout_ms) {
  websocket_message message;
  gateway_event event;

  switch (websocket_message_receive(session->stream, &message, timeout_ms)) {
    case WEBSOCKET_RECEIVE_TIMEOUT:
      return GATEWAY_ALIVE;

    case WEBSOCKET_RECEIVE_MESSAGE:
      return gateway_event_parse(&message, &event)
                 ? handle_event(session, &event)
                 : GATEWAY_ALIVE;

    case WEBSOCKET_RECEIVE_CLOSED:
      journal_error("gateway: Discord closed the connection (code %d)",
                    message.close_code);
      return close_code_is_final(message.close_code) ? GATEWAY_REJECTED
                                                     : GATEWAY_DISCONNECTED;

    default:
      journal_error("gateway: connection lost");
      return GATEWAY_DISCONNECTED;
  }
}
