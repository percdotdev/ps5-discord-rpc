#include "http_client/https_request.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "tls/tls_stream.h"

#define HTTPS_PORT "443"
#define READ_TIMEOUT_MS 15000
#define MAX_HEADER_BYTES 8192
#define USER_AGENT "Mozilla/5.0 (compatible; ps5-discord-rpc)"

/*
 * HTTP/1.0 keeps the exchange simple: the server answers with an
 * unchunked body and closes the connection when it is done.
 */
static int send_request(tls_stream *stream, const https_request *request) {
  const char *body = request->json_body ? request->json_body : "";
  size_t capacity = 1024 + strlen(request->path) + strlen(body) +
                    (request->authorization ? strlen(request->authorization)
                                            : 0);
  char *text = malloc(capacity);
  if (!text) {
    return -1;
  }

  int length = snprintf(text, capacity,
                        "%s %s HTTP/1.0\r\n"
                        "Host: %s\r\n"
                        "User-Agent: " USER_AGENT "\r\n"
                        "Accept: */*\r\n"
                        "Connection: close\r\n",
                        request->method, request->path, request->host);
  if (request->authorization) {
    length += snprintf(text + length, capacity - (size_t)length,
                       "Authorization: %s\r\n", request->authorization);
  }
  if (request->json_body) {
    length += snprintf(text + length, capacity - (size_t)length,
                       "Content-Type: application/json\r\n"
                       "Content-Length: %zu\r\n",
                       strlen(body));
  }
  length += snprintf(text + length, capacity - (size_t)length, "\r\n%s", body);

  int result = tls_stream_write(stream, (const uint8_t *)text, (size_t)length);
  free(text);
  return result;
}

/* Reads until the buffer is full or the server stops sending. */
static size_t read_available(tls_stream *stream, char *buffer,
                             size_t capacity) {
  size_t length = 0;

  while (length < capacity) {
    int count = tls_stream_read(stream, (uint8_t *)buffer + length,
                                capacity - length, READ_TIMEOUT_MS);
    if (count <= 0) {
      break;
    }
    length += (size_t)count;
  }
  return length;
}

static int parse_response(char *raw, size_t length, https_response *response) {
  raw[length] = '\0';

  if (sscanf(raw, "HTTP/%*d.%*d %d", &response->status) != 1) {
    return -1;
  }

  const char *body = strstr(raw, "\r\n\r\n");
  if (body) {
    body += 4;
    response->body_length = length - (size_t)(body - raw);
    if (response->body_length >= sizeof(response->body)) {
      response->body_length = sizeof(response->body) - 1;
    }
    memcpy(response->body, body, response->body_length);
  }
  response->body[response->body_length] = '\0';
  return 0;
}

int https_request_send(const https_request *request,
                       https_response *response) {
  size_t capacity = MAX_HEADER_BYTES + sizeof(response->body);
  char *raw = malloc(capacity + 1);
  tls_stream *stream = raw ? tls_stream_connect(request->host, HTTPS_PORT, request->dns)
                           : NULL;
  int result = -1;

  response->status = 0;
  response->body_length = 0;
  response->body[0] = '\0';

  if (stream && send_request(stream, request) == 0) {
    size_t length = read_available(stream, raw, capacity);
    result = parse_response(raw, length, response);
  }

  tls_stream_close(stream);
  free(raw);
  return result;
}
