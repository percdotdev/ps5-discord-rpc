#include "control_panel/panel_address.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

/* Any routable address works; nothing is ever sent to it. */
#define PROBE_ADDRESS "1.1.1.1"
#define PROBE_PORT 53

/*
 * "Connecting" a UDP socket sends no packets, but makes the system pick
 * the local address it would use to reach the internet: the LAN address.
 */
bool panel_address_describe(int port, char *url, size_t capacity) {
  struct sockaddr_in remote = {.sin_family = AF_INET,
                               .sin_port = htons(PROBE_PORT)};
  struct sockaddr_in local = {0};
  socklen_t local_size = sizeof(local);
  char address[INET_ADDRSTRLEN] = "";

  inet_pton(AF_INET, PROBE_ADDRESS, &remote.sin_addr);

  int probe = socket(AF_INET, SOCK_DGRAM, 0);
  if (probe < 0) {
    return false;
  }

  bool found =
      connect(probe, (struct sockaddr *)&remote, sizeof(remote)) == 0 &&
      getsockname(probe, (struct sockaddr *)&local, &local_size) == 0 &&
      inet_ntop(AF_INET, &local.sin_addr, address, sizeof(address)) != NULL &&
      local.sin_addr.s_addr != 0;
  close(probe);

  if (found) {
    snprintf(url, capacity, "http://%s:%d", address, port);
  }
  return found;
}
