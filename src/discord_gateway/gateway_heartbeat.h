#pragma once

#include "tls/tls_stream.h"

/*
 * The heartbeat loop of a gateway connection. It runs on its own thread
 * and sends OP 1 at the interval Discord asked for (after an initial
 * random jitter). If a heartbeat is not acknowledged before the next one
 * is due, the connection is a zombie and the stream is interrupted so the
 * session notices and reconnects.
 */
typedef struct gateway_heartbeat gateway_heartbeat;

gateway_heartbeat *gateway_heartbeat_start(tls_stream *stream,
                                           long long interval_ms);

/* Records the sequence number of the latest dispatch. */
void gateway_heartbeat_note_sequence(gateway_heartbeat *heartbeat,
                                     long long sequence);

/* Records that Discord acknowledged the last heartbeat (OP 11). */
void gateway_heartbeat_note_ack(gateway_heartbeat *heartbeat);

/* Sends a heartbeat immediately (Discord can request one with OP 1). */
int gateway_heartbeat_send_now(gateway_heartbeat *heartbeat);

/* Stops the thread and releases the heartbeat. */
void gateway_heartbeat_stop(gateway_heartbeat *heartbeat);
