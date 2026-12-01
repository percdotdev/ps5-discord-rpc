#include "control_panel/panel_exchange.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>

#define MAX_HEAD_BYTES 4096
#define HEADER_END "\r\n\r\n"
#define CONTENT_LENGTH_HEADER "content-length:"

/* Finds a header by name, ignoring case. Returns its value or NULL. */
static const char *find_header(const char *head, const char *name) {
  size_t name_length = strlen(name);

  for (const char *line = strchr(head, '\n'); line; line = strchr(line, '\n')) {
    line++;
    if (strncasecmp(line, name, name_length) == 0) {
      return line + name_length;
    }
  }
  return NULL;
}

static bool send_all(int client, const char *bytes, size_t length) {
  while (length > 0) {
    ssize_t sent = send(client, bytes, length, 0);
    if (sent <= 0) {
      return false;
    }
    bytes += sent;
    length -= (size_t)sent;
  }
  return true;
}

bool panel_request_read(int client, panel_request *request) {
  char head[MAX_HEAD_BYTES + 1];
  size_t received = 0;
  char *head_end = NULL;

  /* Read until the blank line that ends the headers. */
  while (!head_end && received < MAX_HEAD_BYTES) {
    ssize_t count = recv(client, head + received, MAX_HEAD_BYTES - received, 0);
    if (count <= 0) {
      return false;
    }
    received += (size_t)count;
    head[received] = '\0';
    head_end = strstr(head, HEADER_END);
  }
  char target[sizeof(request->path) + sizeof(request->query)];
  if (!head_end || sscanf(head, "%7s %383s", request->method, target) != 2) {
    return false;
  }

  char *query = strchr(target, '?');
  if (query) {
    *query++ = '\0';
  }
  snprintf(request->path, sizeof(request->path), "%s", target);
  snprintf(request->query, sizeof(request->query), "%s", query ? query : "");

  /* Whatever followed the headers is the start of the body. */
  const char *body_start = head_end + strlen(HEADER_END);
  size_t body_received = received - (size_t)(body_start - head);
  *head_end = '\0';

  const char *length_header = find_header(head, CONTENT_LENGTH_HEADER);
  size_t body_length = length_header ? (size_t)atol(length_header) : 0;
  if (body_length >= sizeof(request->body) || body_received > body_length) {
    return false;
  }

  memcpy(request->body, body_start, body_received);
  while (body_received < body_length) {
    ssize_t count = recv(client, request->body + body_received,
                         body_length - body_received, 0);
    if (count <= 0) {
      return false;
    }
    body_received += (size_t)count;
  }

  request->body[body_length] = '\0';
  request->body_length = body_length;
  return true;
}

static const char *reason_for(int status) {
  switch (status) {
    case 200: return "OK";
    case 202: return "Accepted";
    case 400: return "Bad Request";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    default: return "Internal Server Error";
  }
}

void panel_respond(int client, int status, const char *content_type,
                   const char *body, size_t length) {
  char head[256];
  int head_length = snprintf(head, sizeof(head),
                             "HTTP/1.1 %d %s\r\n"
                             "Content-Type: %s\r\n"
                             "Content-Length: %zu\r\n"
                             "Cache-Control: no-store\r\n"
                             "Connection: close\r\n"
                             "\r\n",
                             status, reason_for(status), content_type, length);

  if (send_all(client, head, (size_t)head_length)) {
    send_all(client, body, length);
  }
}

void panel_respond_json(int client, int status, const char *json) {
  panel_respond(client, status, "application/json", json, strlen(json));
}
