#include "websocket/websocket_handshake.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "http_client/http_date.h"
#include "journal/journal.h"
#include "websocket/websocket_key.h"

#define RESPONSE_TIMEOUT_MS 15000
#define HEADER_END "\r\n\r\n"
#define ACCEPT_HEADER "\r\nsec-websocket-accept:"
#define DATE_HEADER "\r\ndate:"

static int send_upgrade_request(tls_stream *stream, const char *host,
                                const char *path, const char *key) {
  char request[512];
  int length = snprintf(request, sizeof(request),
                        "GET %s HTTP/1.1\r\n"
                        "Host: %s\r\n"
                        "Upgrade: websocket\r\n"
                        "Connection: Upgrade\r\n"
                        "Sec-WebSocket-Key: %s\r\n"
                        "Sec-WebSocket-Version: 13\r\n"
                        "User-Agent: ps5-discord-rpc\r\n"
                        "\r\n",
                        path, host, key);

  return tls_stream_write(stream, (const uint8_t *)request, (size_t)length);
}

/*
 * Reads the response headers one byte at a time so that nothing past the
 * blank line (the first WebSocket frame) is consumed.
 */
static int read_response_headers(tls_stream *stream, char *headers,
                                 size_t capacity) {
  size_t length = 0;

  while (length + 1 < capacity) {
    int received = tls_stream_read(stream, (uint8_t *)headers + length, 1,
                                   RESPONSE_TIMEOUT_MS);
    if (received != 1) {
      return -1;
    }

    headers[++length] = '\0';
    if (length >= 4 && strcmp(headers + length - 4, HEADER_END) == 0) {
      return 0;
    }
  }
  return -1;
}

static void lowercase_header_names(char *headers) {
  bool in_name = false; /* the status line has no header name */

  for (char *cursor = headers; *cursor; cursor++) {
    if (*cursor == '\n') {
      in_name = true;
    } else if (*cursor == ':') {
      in_name = false;
    } else if (in_name) {
      *cursor = (char)tolower((unsigned char)*cursor);
    }
  }
}

static bool accept_matches(char *headers, const char *expected) {
  lowercase_header_names(headers);

  const char *value = strstr(headers, ACCEPT_HEADER);
  if (!value) {
    return false;
  }
  value += strlen(ACCEPT_HEADER);
  while (*value == ' ') {
    value++;
  }

  size_t length = strlen(expected);
  return strncmp(value, expected, length) == 0 && value[length] == '\r';
}

int websocket_handshake(tls_stream *stream, const char *host,
                        const char *path, long long *server_time_ms) {
  char key[WEBSOCKET_KEY_SIZE];
  char expected_accept[WEBSOCKET_ACCEPT_SIZE];
  char headers[2048];

  websocket_key_generate(key);
  websocket_key_expected_accept(key, expected_accept);

  if (send_upgrade_request(stream, host, path, key) != 0 ||
      read_response_headers(stream, headers, sizeof(headers)) != 0) {
    journal_error("websocket: no response to the upgrade request");
    return -1;
  }

  if (strncmp(headers, "HTTP/1.1 101", 12) != 0) {
    journal_error("websocket: upgrade refused: %.32s", headers);
    return -1;
  }
  if (!accept_matches(headers, expected_accept)) {
    journal_error("websocket: server sent a wrong Sec-WebSocket-Accept");
    return -1;
  }

  /* accept_matches lowercased the header names. */
  const char *date = strstr(headers, DATE_HEADER);
  *server_time_ms = 0;
  if (date) {
    http_date_parse(date + strlen(DATE_HEADER), server_time_ms);
  }
  return 0;
}
