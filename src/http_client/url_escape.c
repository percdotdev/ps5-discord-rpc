#include "http_client/url_escape.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

static bool is_unreserved(unsigned char character) {
  return isalnum(character) || strchr("-._~", character) != NULL;
}

bool url_escape(const char *text, char *escaped, size_t capacity) {
  size_t length = 0;

  for (const unsigned char *cursor = (const unsigned char *)text;
       *cursor != '\0'; cursor++) {
    size_t needed = is_unreserved(*cursor) ? 1 : 3;
    if (length + needed >= capacity) {
      escaped[0] = '\0';
      return false;
    }
    if (needed == 1) {
      escaped[length] = (char)*cursor;
    } else {
      snprintf(escaped + length, capacity - length, "%%%02X", *cursor);
    }
    length += needed;
  }

  if (capacity == 0) {
    return false;
  }
  escaped[length] = '\0';
  return true;
}
