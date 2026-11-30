#pragma once

#include <stdbool.h>
#include <stdint.h>

/*
 * Resolves a host name by asking a public DNS server directly, instead of
 * the DNS server the console is configured to use.
 *
 * Consoles commonly run a local DNS filter that blocks Sony's domains.
 * This is how the daemon can still look up cover art when the user allows
 * it. The answer is not authenticated, which is fine here: every
 * connection made with it is verified by TLS afterwards.
 *
 * address receives the IPv4 address in network order.
 */
bool public_dns_resolve(const char *host, uint8_t address[4]);
