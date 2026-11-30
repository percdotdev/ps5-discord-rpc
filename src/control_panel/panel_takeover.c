#include "control_panel/panel_takeover.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define ANSWER_TIMEOUT_SEC 3
#define SHUTDOWN_REQUEST          \
  "POST /api/shutdown HTTP/1.1\r\n" \
  "Host: localhost\r\n"           \
  "Content-Length: 0\r\n"         \
  "Connection: close\r\n"         \
  "\r\n"
#define ACCEPTED_ANSWER "HTTP/1.1 200"

bool panel_takeover_request(int port) {
  struct sockaddr_in console = {.sin_family = AF_INET,
                                .sin_port = htons((uint16_t)port),
                                .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
  struct timeval timeout = {.tv_sec = ANSWER_TIMEOUT_SEC};
  char answer[32] = "";

  int link = socket(AF_INET, SOCK_STREAM, 0);
  if (link < 0) {
    return false;
  }
  setsockopt(link, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  setsockopt(link, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

  bool accepted =
      connect(link, (struct sockaddr *)&console, sizeof(console)) == 0 &&
      send(link, SHUTDOWN_REQUEST, strlen(SHUTDOWN_REQUEST), 0) > 0 &&
      recv(link, answer, sizeof(answer) - 1, 0) > 0 &&
      strncmp(answer, ACCEPTED_ANSWER, strlen(ACCEPTED_ANSWER)) == 0;

  close(link);
  return accepted;
}
