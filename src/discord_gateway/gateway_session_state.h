#pragma once

#include <stdbool.h>

#include "discord_gateway/gateway_heartbeat.h"
#include "tls/tls_stream.h"

/* Internal to discord_gateway: the state behind a gateway_session. */
struct gateway_session {
  tls_stream *stream;
  gateway_heartbeat *heartbeat;
  bool ready;
};
