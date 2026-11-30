#pragma once

#include "dns/dns_policy.h"

/*
 * Resolves host and opens a TCP connection with send/receive timeouts.
 * Returns the socket descriptor, or -1 on failure.
 */
int tcp_socket_connect(const char *host, const char *port, dns_policy dns);

/* Waits until the socket has data to read. Returns 1 if readable, 0 on
 * timeout and -1 on error. */
int tcp_socket_wait_readable(int socket_fd, int timeout_ms);
