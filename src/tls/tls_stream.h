#pragma once

#include <stddef.h>
#include <stdint.h>

#include "dns/dns_policy.h"

/*
 * A verified TLS client connection.
 *
 * One thread may read while another writes: every TLS operation is
 * serialised internally, and each write is delivered as one unit.
 */
typedef struct tls_stream tls_stream;

#define TLS_STREAM_TIMEOUT 0
#define TLS_STREAM_CLOSED (-1)

/* Connects and completes the TLS handshake. Returns NULL on failure. */
tls_stream *tls_stream_connect(const char *host, const char *port,
                               dns_policy dns);

/* Writes the whole buffer. Returns 0 on success, -1 on failure. */
int tls_stream_write(tls_stream *stream, const uint8_t *bytes, size_t length);

/*
 * Reads up to capacity bytes, waiting at most timeout_ms for data to
 * arrive. Returns the byte count, TLS_STREAM_TIMEOUT or TLS_STREAM_CLOSED.
 */
int tls_stream_read(tls_stream *stream, uint8_t *bytes, size_t capacity,
                    int timeout_ms);

/* Forces any blocked or future read/write to fail. Safe from any thread. */
void tls_stream_interrupt(tls_stream *stream);

void tls_stream_close(tls_stream *stream);
