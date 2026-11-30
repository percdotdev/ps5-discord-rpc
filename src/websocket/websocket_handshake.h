#pragma once

#include "tls/tls_stream.h"

/*
 * Performs the RFC 6455 opening handshake (HTTP/1.1 Upgrade) and verifies
 * the server's Sec-WebSocket-Accept answer. Returns 0 on success.
 *
 * server_time_ms receives the server's clock (Unix time, from its Date
 * header), or 0 if the server did not say.
 */
int websocket_handshake(tls_stream *stream, const char *host,
                        const char *path, long long *server_time_ms);
