#include "control_panel/panel_server.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "control_panel/panel_exchange.h"
#include "control_panel/panel_routes.h"
#include "journal/journal.h"

#define PENDING_CONNECTIONS 8
#define CLIENT_TIMEOUT_SEC 5

static int open_listener(int port) {
  struct sockaddr_in address = {
      .sin_family = AF_INET,
      .sin_port = htons((uint16_t)port),
      .sin_addr.s_addr = htonl(INADDR_ANY),
  };
  int enabled = 1;

  int listener = socket(AF_INET, SOCK_STREAM, 0);
  if (listener < 0) {
    return -1;
  }
  setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled));

  if (bind(listener, (struct sockaddr *)&address, sizeof(address)) != 0 ||
      listen(listener, PENDING_CONNECTIONS) != 0) {
    int reason = errno;
    close(listener);
    errno = reason;
    return -1;
  }
  return listener;
}

static void serve_client(int client, bool is_from_console) {
  struct timeval timeout = {.tv_sec = CLIENT_TIMEOUT_SEC};
  setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

  panel_request *request = malloc(sizeof(*request));
  if (request && panel_request_read(client, request)) {
    request->is_from_console = is_from_console;
    panel_routes_handle(client, request);
  }
  free(request);
  close(client);
}

static void *serve_forever(void *context) {
  int listener = (int)(intptr_t)context;

  for (;;) {
    struct sockaddr_in peer = {0};
    socklen_t peer_size = sizeof(peer);
    int client = accept(listener, (struct sockaddr *)&peer, &peer_size);
    if (client >= 0) {
      serve_client(client, peer.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
    }
  }
  return NULL;
}

int panel_server_start(int port) {
  pthread_t thread;
  int listener = open_listener(port);

  if (listener < 0) {
    bool port_is_busy = errno == EADDRINUSE;
    journal_error("control panel: cannot listen on port %d", port);
    return port_is_busy ? PANEL_SERVER_PORT_BUSY : -1;
  }
  if (pthread_create(&thread, NULL, serve_forever,
                     (void *)(intptr_t)listener) != 0) {
    close(listener);
    return -1;
  }

  pthread_detach(thread);
  journal_info("control panel: listening on port %d", port);
  return 0;
}
