#pragma once

#include <stddef.h>

#include "tls/tls_stream.h"

typedef enum {
  WEBSOCKET_CONTINUATION = 0x0,
  WEBSOCKET_TEXT = 0x1,
  WEBSOCKET_BINARY = 0x2,
  WEBSOCKET_CLOSE = 0x8,
  WEBSOCKET_PING = 0x9,
  WEBSOCKET_PONG = 0xA,
} websocket_opcode;

/*
 * Sends one final, masked client frame. The frame is written as a single
 * unit, so frames sent from different threads never interleave.
 * Returns 0 on success.
 */
int websocket_frame_send(tls_stream *stream, websocket_opcode opcode,
                         const void *payload, size_t length);

int websocket_frame_send_text(tls_stream *stream, const char *text);
