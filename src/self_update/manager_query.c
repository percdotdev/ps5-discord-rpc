#include "self_update/manager_query.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static bool is_unreserved(unsigned char character) {
  return isalnum(character) || strchr("-._~", character) != NULL;
}

bool manager_query_for_slot(char *query, size_t capacity,
                            const char *endpoint, const char *slot) {
  int written = snprintf(query, capacity, "%s?slot=", endpoint);
  if (written < 0 || (size_t)written >= capacity) {
    return false;
  }
  size_t length = (size_t)written;

  for (const unsigned char *cursor = (const unsigned char *)slot;
       *cursor != '\0'; cursor++) {
    size_t needed = is_unreserved(*cursor) ? 1 : 3;
    if (length + needed >= capacity) {
      return false;
    }
    if (needed == 1) {
      query[length] = (char)*cursor;
    } else {
      snprintf(query + length, capacity - length, "%%%02X", *cursor);
    }
    length += needed;
  }

  query[length] = '\0';
  return true;
}
