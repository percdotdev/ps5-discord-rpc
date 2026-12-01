#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Minimal read-only JSON access. A json_slice points into the caller's
 * text; nothing is allocated. The reader tolerates truncated documents:
 * values that are cut off are simply reported as not found.
 */
typedef struct {
  const char *start;
  const char *end; /* exclusive */
} json_slice;

json_slice json_slice_of(const char *text, size_t length);

/* Looks up a key in an object slice. */
bool json_object_get(json_slice object, const char *key, json_slice *value);

/* Reports the first element of an array slice. */
bool json_array_first(json_slice array, json_slice *element);

/* Reports the element that follows `previous` in the same array. */
bool json_array_next(json_slice array, json_slice previous,
                     json_slice *element);

bool json_read_integer(json_slice value, long long *number);

bool json_read_boolean(json_slice value, bool *flag);

/* Decodes a JSON string (including \uXXXX escapes) into UTF-8. */
bool json_read_string(json_slice value, char *text, size_t capacity);
