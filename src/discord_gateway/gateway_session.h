#pragma once

#include <stdbool.h>

#include "discord_gateway/presence.h"

/*
 * One connection to the Discord Gateway, from the TLS handshake through
 * Hello, Identify and heartbeating. A session is never repaired: when it
 * ends, close it and open a new one.
 */
typedef struct gateway_session gateway_session;

typedef enum {
  GATEWAY_ALIVE,        /* keep going */
  GATEWAY_DISCONNECTED, /* connection ended; reconnecting may help */
  GATEWAY_REJECTED,     /* Discord refused the token; do not retry */
} gateway_status;

/* Connects and identifies, showing the given presence. NULL on failure. */
gateway_session *gateway_session_open(const char *token,
                                      const presence *shown);

/*
 * Handles incoming gateway traffic for up to timeout_ms. Call this in a
 * loop; it is what notices disconnects.
 */
gateway_status gateway_session_process(gateway_session *session,
                                       int timeout_ms);

/* True once Discord has confirmed the login (READY). */
bool gateway_session_is_ready(const gateway_session *session);

/* Sends OP 3. Returns 0 on success. */
int gateway_session_show(gateway_session *session, const presence *shown);

void gateway_session_close(gateway_session *session);
