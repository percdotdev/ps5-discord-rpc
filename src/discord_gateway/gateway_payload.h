#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "discord_gateway/presence.h"

#define GATEWAY_PAYLOAD_CAPACITY 8192

/*
 * Builders for the JSON payloads this client sends to the gateway.
 * Each returns false if the payload did not fit in the buffer.
 */

/* OP 1: heartbeat carrying the last received sequence number (or null). */
bool gateway_payload_heartbeat(char *payload, size_t capacity,
                               bool has_sequence, long long sequence);

/* OP 2: identify, including the presence to show from the first moment. */
bool gateway_payload_identify(char *payload, size_t capacity,
                              const char *token, const presence *shown);

/* OP 3: presence update. */
bool gateway_payload_presence(char *payload, size_t capacity,
                              const presence *shown);
