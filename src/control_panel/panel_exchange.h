#pragma once

#include <stdbool.h>
#include <stddef.h>

/* One HTTP request/response exchange with a browser. */
typedef struct {
  char method[8];
  char path[128];  /* without the query string */
  char query[256]; /* what followed the "?", still percent-encoded */
  char body[4096];
  size_t body_length;
  bool is_from_console; /* sent from the console itself, not the network */
} panel_request;

/* Reads and parses a request. Returns false if it is malformed. */
bool panel_request_read(int client, panel_request *request);

/* Sends a complete response and nothing else on this connection. */
void panel_respond(int client, int status, const char *content_type,
                   const char *body, size_t length);

void panel_respond_json(int client, int status, const char *json);
