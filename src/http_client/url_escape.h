#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Percent-encodes text for use inside a URL path or query value.
 * Returns false, leaving `escaped` empty, if it does not fit.
 */
bool url_escape(const char *text, char *escaped, size_t capacity);
