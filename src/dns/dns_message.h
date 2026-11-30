#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define DNS_MESSAGE_CAPACITY 512

/*
 * Encoding and decoding of the one DNS exchange the daemon needs:
 * "what is the IPv4 address of this host?".
 */

/* Writes an A-record query. Returns its size, or 0 if the name is invalid. */
size_t dns_message_write_query(uint8_t *message, size_t capacity,
                               uint16_t query_id, const char *host);

/*
 * Reads the first IPv4 address out of a response to the given query.
 * address receives the four bytes in network order.
 */
bool dns_message_read_address(const uint8_t *message, size_t size,
                              uint16_t query_id, uint8_t address[4]);
