#include "control_panel/panel_server.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include "clock/clock.h"
#include "control_panel/panel_exchange.h"
#include "control_panel/panel_routes.h"
#include "journal/journal.h"
#include "network_watch/network_watch.h"

#define PENDING_CONNECTIONS 8
#define CLIENT_TIMEOUT_SEC 5
#define WAKE_UP_MS 1000      /* how soon a network change is noticed */
#define REOPEN_RETRY_MS 1000

static int panel_port;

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

/*
 * After Rest Mode or a network change the listening socket can be dead
 * without saying so; a fresh one is opened, as PS5 Payload Manager does.
 * Keeps trying once a second until the port can be had again.
 */
static int reopen_listener(int listener, int port) {
  if (listener >= 0) {
    close(listener);
  }
  for (;;) {
    listener = open_listener(port);
    if (listener >= 0) {
      journal_info("control panel: listening on port %d again", port);
      return listener;
    }
    clock_sleep_ms(REOPEN_RETRY_MS);
  }
}

/* A failed accept that will not go away by itself. */
static bool listener_is_broken(void) {
  return errno != EINTR && errno != EAGAIN &&
         errno != ECONNABORTED && errno != EMFILE && errno != ENFILE;
}

static void *serve_forever(void *context) {
  int listener = (int)(intptr_t)context;
  unsigned network_seen = network_watch_generation();

  for (;;) {
    if (network_watch_generation() != network_seen) {
      network_seen = network_watch_generation();
      listener = reopen_listener(listener, panel_port);
    }

    struct pollfd waiting = {.fd = listener, .events = POLLIN};
    int ready = poll(&waiting, 1, WAKE_UP_MS);
    if (ready <= 0) {
      continue;
    }
    if (waiting.revents & (POLLERR | POLLHUP | POLLNVAL)) {
      listener = reopen_listener(listener, panel_port);
      continue;
    }

    struct sockaddr_in peer = {0};
    socklen_t peer_size = sizeof(peer);
    int client = accept(listener, (struct sockaddr *)&peer, &peer_size);
    if (client >= 0) {
      serve_client(client, peer.sin_addr.s_addr == htonl(INADDR_LOOPBACK));
    } else if (listener_is_broken()) {
      listener = reopen_listener(listener, panel_port);
    } else {
      clock_sleep_ms(WAKE_UP_MS / 10); /* out of descriptors; let them free */
    }
  }
  return NULL;
}

int panel_server_start(int port) {
  pthread_t thread;
  int listener = open_listener(port);
  panel_port = port;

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
