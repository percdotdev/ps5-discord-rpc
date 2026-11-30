#include "self_update/payload_manager.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#define MANAGER_PORT 8084
#define ANSWER_TIMEOUT_SEC 120 /* an update downloads the new payload */
#define REQUEST_CAPACITY 512
#define RESPONSE_CAPACITY 8192
#define HEADERS_END "\r\n\r\n"

static int connect_to_manager(void) {
  struct sockaddr_in manager = {.sin_family = AF_INET,
                                .sin_port = htons(MANAGER_PORT),
                                .sin_addr.s_addr = htonl(INADDR_LOOPBACK)};
  struct timeval timeout = {.tv_sec = ANSWER_TIMEOUT_SEC};

  int link = socket(AF_INET, SOCK_STREAM, 0);
  if (link < 0) {
    return -1;
  }
  setsockopt(link, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  setsockopt(link, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

  if (connect(link, (struct sockaddr *)&manager, sizeof(manager)) != 0) {
    close(link);
    return -1;
  }
  return link;
}

/* The header on every request is the one the API requires on POST. */
static int send_request(int link, const char *method, const char *query) {
  char request[REQUEST_CAPACITY];
  int length = snprintf(request, sizeof(request),
                        "%s /api/v1/%s HTTP/1.1\r\n"
                        "Host: 127.0.0.1:%d\r\n"
                        "X-PLDMGR-Request: 1\r\n"
                        "Content-Length: 0\r\n"
                        "Connection: close\r\n"
                        "\r\n",
                        method, query, MANAGER_PORT);

  if (length < 0 || (size_t)length >= sizeof(request)) {
    return -1;
  }
  return send(link, request, (size_t)length, 0) == length ? 0 : -1;
}

/* Reads until the manager closes the connection. Returns the byte count. */
static size_t receive_response(int link, char *response, size_t capacity) {
  size_t total = 0;

  while (total + 1 < capacity) {
    long received = recv(link, response + total, capacity - 1 - total, 0);
    if (received <= 0) {
      break;
    }
    total += (size_t)received;
  }
  response[total] = '\0';
  return total;
}

int payload_manager_request(const char *method, const char *query,
                            char *answer, size_t capacity) {
  char response[RESPONSE_CAPACITY];

  int link = connect_to_manager();
  if (link < 0) {
    return -1;
  }

  size_t received = 0;
  if (send_request(link, method, query) == 0) {
    received = receive_response(link, response, sizeof(response));
  }
  close(link);
  if (received == 0) {
    return -1;
  }

  /* The body is one JSON object; whatever precedes it is framing. */
  const char *headers_end = strstr(response, HEADERS_END);
  const char *json = headers_end ? strchr(headers_end, '{') : NULL;
  if (!json) {
    answer[0] = '\0';
    return 0;
  }
  return snprintf(answer, capacity, "%s", json) < (int)capacity
             ? (int)strlen(answer)
             : 0;
}
