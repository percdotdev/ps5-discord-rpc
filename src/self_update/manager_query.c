#include "self_update/manager_query.h"

#include <stdio.h>

#include "http_client/url_escape.h"

bool manager_query_for_slot(char *query, size_t capacity,
                            const char *endpoint, const char *slot) {
  int written = snprintf(query, capacity, "%s?slot=", endpoint);
  if (written < 0 || (size_t)written >= capacity) {
    return false;
  }
  return url_escape(slot, query + written, capacity - (size_t)written);
}
