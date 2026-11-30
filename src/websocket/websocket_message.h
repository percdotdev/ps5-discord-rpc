#pragma once

#include <stddef.h>
#include <stdint.h>

#include "tls/tls_stream.h"

#define WEBSOCKET_HEAD_CAPACITY 8192
#define WEBSOCKET_TAIL_CAPACITY 512

/*
 * A received message. Messages can be very large (Discord's READY event
 * runs to megabytes), so only the first and last bytes are kept; that is
 * where the fields this daemon needs live. Both parts are NUL-terminated.
 */
typedef struct {
  char head[WEBSOCKET_HEAD_CAPACITY + 1];
  size_t head_length;
  char tail[WEBSOCKET_TAIL_CAPACITY + 1];
  size_t tail_length;
  size_t total_length;
  uint16_t close_code; /* set when the result is WEBSOCKET_RECEIVE_CLOSED */
} websocket_message;

typedef enum {
  WEBSOCKET_RECEIVE_MESSAGE, /* a complete text or binary message */
  WEBSOCKET_RECEIVE_TIMEOUT, /* nothing arrived within timeout_ms */
  WEBSOCKET_RECEIVE_CLOSED,  /* the server sent a close frame */
  WEBSOCKET_RECEIVE_FAILED,  /* connection lost or protocol error */
} websocket_receive_result;

/*
 * Waits up to timeout_ms for a message to start, then reads it to the
 * end. Fragments are reassembled and pings are answered automatically.
 */
websocket_receive_result websocket_message_receive(tls_stream *stream,
                                                   websocket_message *message,
                                                   int timeout_ms);
