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

/* Splits a raw response into status and body. Returns the body length. */
static long parse_response(char *raw, size_t length, int *status, char *body,
                           size_t capacity) {
  raw[length] = '\0';

  if (sscanf(raw, "HTTP/%*d.%*d %d", status) != 1) {
    return -1;
  }

  size_t body_length = 0;
  const char *received = strstr(raw, "\r\n\r\n");
  if (received) {
    received += 4;
    body_length = length - (size_t)(received - raw);
    if (body_length >= capacity) {
      body_length = capacity - 1;
    }
    memcpy(body, received, body_length);
  }
  body[body_length] = '\0';
  return (long)body_length;
}

long https_request_fetch(const https_request *request, int *status, char *body,
                         size_t capacity) {
  size_t raw_capacity = MAX_HEADER_BYTES + capacity;
  char *raw = malloc(raw_capacity + 1);
  tls_stream *stream =
      raw ? tls_stream_connect(request->host, HTTPS_PORT, request->dns) : NULL;
  long body_length = -1;

  *status = 0;
  body[0] = '\0';

  if (stream && send_request(stream, request) == 0) {
    size_t length = read_available(stream, raw, raw_capacity);
    body_length = parse_response(raw, length, status, body, capacity);
  }

  tls_stream_close(stream);
  free(raw);
  return body_length;
}

int https_request_send(const https_request *request,
                       https_response *response) {
  long length = https_request_fetch(request, &response->status, response->body,
                                    sizeof(response->body));
  response->body_length = length < 0 ? 0 : (size_t)length;
  return length < 0 ? -1 : 0;
}
