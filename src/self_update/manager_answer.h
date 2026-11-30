#pragma once

#include <stdbool.h>
#include <stddef.h>

#define MANAGER_SLOT_SIZE 128
#define MANAGER_VERSION_SIZE 32
#define MANAGER_ERROR_SIZE 32

/*
 * Reads PS5 Payload Manager's JSON answers (Payload API v1). Fields this
 * daemon does not know are ignored, as the API asks.
 */

/* What `status` says about the copy of this payload the manager installed. */
typedef struct {
  bool installed;        /* the manager has a copy of this payload */
  bool update_available; /* and `update` would install something newer */
  bool stale;            /* the manager could not reach the catalogue */
  char slot[MANAGER_SLOT_SIZE]; /* names the copy for `update` and `launch` */
  char installed_version[MANAGER_VERSION_SIZE];
  char latest_version[MANAGER_VERSION_SIZE];
} manager_status;

/*
 * Writes the answer's error code ("busy", "api_disabled", ...) into `code`,
 * or an empty string if the request succeeded. An answer that is not the
 * manager's JSON at all is reported as "unreadable".
 */
void manager_answer_error(const char *json, size_t length, char *code,
                          size_t capacity);

/* `info`: is the API switched on? False if the answer cannot be read. */
bool manager_answer_info(const char *json, size_t length, bool *is_enabled);

/* `status`: false if the answer cannot be read. */
bool manager_answer_status(const char *json, size_t length,
                           manager_status *status);

/*
 * `update`: whether a newer version was stored, and the slot it is in now
 * (left untouched if the answer names none).
 */
bool manager_answer_update(const char *json, size_t length, bool *was_updated,
                           char *slot, size_t slot_capacity);
