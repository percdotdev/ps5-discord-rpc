#include "tls/tcp_socket.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include "dns/public_dns.h"
#include "journal/journal.h"

#define SOCKET_TIMEOUT_SEC 15
#define LOOPBACK_NETWORK 127

/*
 * DNS filters answer for blocked hosts with 0.0.0.0 or a loopback
 * address. Connecting to those would reach the console itself.
 */
static bool is_blocked_answer(const struct sockaddr_in *address) {
  const uint8_t *octets = (const uint8_t *)&address->sin_addr;
  return address->sin_addr.s_addr == 0 || octets[0] == LOOPBACK_NETWORK;
}

static int connect_to(const struct sockaddr_in *address) {
  struct timeval timeout = {.tv_sec = SOCKET_TIMEOUT_SEC, .tv_usec = 0};

  int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (socket_fd < 0) {
    return -1;
  }
  setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  setsockopt(socket_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

  if (connect(socket_fd, (const struct sockaddr *)address, sizeof(*address)) !=
      0) {
    close(socket_fd);
    return -1;
  }
  return socket_fd;
}

static int connect_with_system_dns(const char *host, const char *port) {
  struct addrinfo hints = {.ai_family = AF_INET, .ai_socktype = SOCK_STREAM};
  struct addrinfo *answers = NULL;

  if (getaddrinfo(host, port, &hints, &answers) != 0) {
    return -1;
  }

  int socket_fd = -1;
  for (struct addrinfo *answer = answers; answer && socket_fd < 0;
       answer = answer->ai_next) {
    const struct sockaddr_in *address =
        (const struct sockaddr_in *)answer->ai_addr;
    if (answer->ai_family == AF_INET && !is_blocked_answer(address)) {
      socket_fd = connect_to(address);
    }
  }

  freeaddrinfo(answers);
  return socket_fd;
}

static int connect_with_public_dns(const char *host, const char *port) {
  struct sockaddr_in address = {.sin_family = AF_INET,
                                .sin_port = htons((uint16_t)atoi(port))};
  uint8_t octets[4];

  if (!public_dns_resolve(host, octets)) {
    return -1;
  }
  memcpy(&address.sin_addr, octets, sizeof(octets));

  journal_info("dns: console DNS has no address for %s, used public DNS",
               host);
  return connect_to(&address);
}

int tcp_socket_connect(const char *host, const char *port, dns_policy dns) {
  int socket_fd = connect_with_system_dns(host, port);

  if (socket_fd < 0 && dns == DNS_PUBLIC_FALLBACK) {
    socket_fd = connect_with_public_dns(host, port);
  }
  return socket_fd;
}

int tcp_socket_wait_readable(int socket_fd, int timeout_ms) {
  struct pollfd waiter = {.fd = socket_fd, .events = POLLIN};
  int ready = poll(&waiter, 1, timeout_ms);

  if (ready < 0) {
    return -1;
  }
  return ready > 0 ? 1 : 0;
}
