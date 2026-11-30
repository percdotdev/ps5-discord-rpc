#pragma once

#include "tls/tls_stream.h"

/*
 * Performs the RFC 6455 opening handshake (HTTP/1.1 Upgrade) and verifies
 * the server's Sec-WebSocket-Accept answer. Returns 0 on success.
 */
int websocket_handshake(tls_stream *stream, const char *host,
                        const char *path);
