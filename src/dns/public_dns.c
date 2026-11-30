#include "dns/public_dns.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "dns/dns_message.h"

#define DNS_PORT 53
#define ANSWER_TIMEOUT_SEC 3

static const char *const public_servers[] = {"1.1.1.1", "8.8.8.8"};

static bool ask(const char *server, const char *host, uint8_t address[4]) {
  uint8_t message[DNS_MESSAGE_CAPACITY];
  uint16_t query_id = (uint16_t)arc4random_uniform(0x10000);
  size_t query_size =
      dns_message_write_query(message, sizeof(message), query_id, host);
  if (query_size == 0) {
    return false;
  }

  struct sockaddr_in destination = {.sin_family = AF_INET,
                                    .sin_port = htons(DNS_PORT)};
  inet_pton(AF_INET, server, &destination.sin_addr);

  int query_socket = socket(AF_INET, SOCK_DGRAM, 0);
  if (query_socket < 0) {
    return false;
  }
  struct timeval timeout = {.tv_sec = ANSWER_TIMEOUT_SEC};
  setsockopt(query_socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

  /* connect() makes the socket accept answers from this server only. */
  bool found = false;
  if (connect(query_socket, (struct sockaddr *)&destination,
              sizeof(destination)) == 0 &&
      send(query_socket, message, query_size, 0) == (ssize_t)query_size) {
    ssize_t answer_size = recv(query_socket, message, sizeof(message), 0);
    found = answer_size > 0 &&
            dns_message_read_address(message, (size_t)answer_size, query_id,
                                     address);
  }

  close(query_socket);
  return found;
}

bool public_dns_resolve(const char *host, uint8_t address[4]) {
  size_t count = sizeof(public_servers) / sizeof(public_servers[0]);

  for (size_t i = 0; i < count; i++) {
    if (ask(public_servers[i], host, address)) {
      return true;
    }
  }
  return false;
}
