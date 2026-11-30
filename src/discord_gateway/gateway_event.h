#pragma once

#include <stdbool.h>

#include "websocket/websocket_message.h"

typedef enum {
  GATEWAY_OP_DISPATCH = 0,
  GATEWAY_OP_HEARTBEAT = 1,
  GATEWAY_OP_IDENTIFY = 2,
  GATEWAY_OP_PRESENCE_UPDATE = 3,
  GATEWAY_OP_RECONNECT = 7,
  GATEWAY_OP_INVALID_SESSION = 9,
  GATEWAY_OP_HELLO = 10,
  GATEWAY_OP_HEARTBEAT_ACK = 11,
} gateway_opcode;

/* The parts of an incoming gateway payload that this client acts on. */
typedef struct {
  int opcode;
  bool has_sequence;
  long long sequence;
  char type[32];                   /* dispatch name, e.g. "READY" */
  long long heartbeat_interval_ms; /* only set for GATEWAY_OP_HELLO */
} gateway_event;

/* Returns false if the message is not a recognisable gateway payload. */
bool gateway_event_parse(const websocket_message *message,
                         gateway_event *event);
