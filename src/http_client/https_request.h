#pragma once

#include <stddef.h>

#include "dns/dns_policy.h"

/*
 * One-shot HTTPS requests for the small JSON APIs the daemon calls.
 * Each request opens its own verified TLS connection and closes it.
 */
typedef struct {
  const char *method; /* "GET" or "POST" */
  const char *host;
  const char *path;
  const char *authorization; /* Authorization header value, or NULL */
  const char *json_body;     /* request body, or NULL */
  dns_policy dns;            /* defaults to DNS_SYSTEM_ONLY */
} https_request;

typedef struct {
  int status;         /* HTTP status code */
  char body[16384];   /* NUL-terminated, truncated if larger */
  size_t body_length;
} https_response;

/* Returns 0 once a response status was received, -1 otherwise. */
int https_request_send(const https_request *request, https_response *response);

/*
 * For answers too large for https_response: the body goes into the
 * caller's buffer, NUL-terminated and truncated if larger. Returns the
 * body length, or -1 if no response status was received.
 */
long https_request_fetch(const https_request *request, int *status, char *body,
                         size_t capacity);
