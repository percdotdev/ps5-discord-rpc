#include "control_panel/panel_query.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* Decodes text up to the next "&" into value. */
static void decode(const char *text, char *value, size_t capacity) {
  size_t length = 0;

  while (*text != '\0' && *text != '&' && length + 1 < capacity) {
    if (*text == '%' && isxdigit((unsigned char)text[1]) &&
        isxdigit((unsigned char)text[2])) {
      char digits[3] = {text[1], text[2], '\0'};
      value[length++] = (char)strtol(digits, NULL, 16);
      text += 3;
    } else {
      value[length++] = *text == '+' ? ' ' : *text;
      text++;
    }
  }
  value[length] = '\0';
}

bool panel_query_read(const char *query, const char *key, char *value,
                      size_t capacity) {
  size_t key_length = strlen(key);

  for (const char *pair = query; pair && *pair;) {
    if (strncmp(pair, key, key_length) == 0 && pair[key_length] == '=') {
      decode(pair + key_length + 1, value, capacity);
      return true;
    }
    pair = strchr(pair, '&');
    if (pair) {
      pair++;
    }
  }

  value[0] = '\0';
  return false;
}
