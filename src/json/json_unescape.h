#pragma once

#include <stddef.h>

/*
 * Decodes the body of a JSON string (the text between the quotes) into
 * NUL-terminated UTF-8, truncating at a character boundary if needed.
 */
void json_unescape(const char *start, const char *end, char *text,
                   size_t capacity);
