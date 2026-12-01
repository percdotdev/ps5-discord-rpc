#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Reads one value out of a request's query string ("q=elden+ring&x=1"),
 * decoding percent escapes. Returns false if the key is not there.
 */
bool panel_query_read(const char *query, const char *key, char *value,
                      size_t capacity);
