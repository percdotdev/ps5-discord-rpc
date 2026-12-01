#include "json/json_reader.h"

#include <stdlib.h>
#include <string.h>

#include "json/json_scanner.h"
#include "json/json_unescape.h"

json_slice json_slice_of(const char *text, size_t length) {
  json_slice slice = {text, text + length};
  return slice;
}

static bool key_matches(const char *key_start, const char *key_end,
                        const char *key) {
  size_t length = (size_t)(key_end - key_start) - 2; /* without the quotes */
  return strlen(key) == length && memcmp(key_start + 1, key, length) == 0;
}

bool json_object_get(json_slice object, const char *key, json_slice *value) {
  const char *end = object.end;
  const char *cursor = json_skip_whitespace(object.start, end);
  if (!cursor || *cursor != '{') {
    return false;
  }
  cursor++;

  for (;;) {
    const char *key_start = json_skip_whitespace(cursor, end);
    const char *key_end = key_start ? json_skip_string(key_start, end) : NULL;
    const char *colon = key_end ? json_skip_whitespace(key_end, end) : NULL;
    if (!colon || *colon != ':') {
      return false;
    }

    const char *value_start = json_skip_whitespace(colon + 1, end);
    const char *value_end =
        value_start ? json_skip_value(value_start, end) : NULL;
    if (!value_end) {
      return false;
    }

    if (key_matches(key_start, key_end, key)) {
      value->start = value_start;
      value->end = value_end;
      return true;
    }

    cursor = json_skip_whitespace(value_end, end);
    if (!cursor || *cursor != ',') {
      return false;
    }
    cursor++;
  }
}

bool json_array_first(json_slice array, json_slice *element) {
  const char *cursor = json_skip_whitespace(array.start, array.end);
  if (!cursor || *cursor != '[') {
    return false;
  }

  const char *start = json_skip_whitespace(cursor + 1, array.end);
  const char *end = start ? json_skip_value(start, array.end) : NULL;
  if (!end || *start == ']') {
    return false;
  }

  element->start = start;
  element->end = end;
  return true;
}

bool json_array_next(json_slice array, json_slice previous,
                     json_slice *element) {
  const char *comma = json_skip_whitespace(previous.end, array.end);
  if (!comma || *comma != ',') {
    return false;
  }

  const char *start = json_skip_whitespace(comma + 1, array.end);
  const char *end = start ? json_skip_value(start, array.end) : NULL;
  if (!end) {
    return false;
  }

  element->start = start;
  element->end = end;
  return true;
}

static bool slice_equals(json_slice value, const char *text) {
  size_t length = (size_t)(value.end - value.start);
  return strlen(text) == length && memcmp(value.start, text, length) == 0;
}

bool json_read_boolean(json_slice value, bool *flag) {
  if (slice_equals(value, "true")) {
    *flag = true;
    return true;
  }
  if (slice_equals(value, "false")) {
    *flag = false;
    return true;
  }
  return false;
}

bool json_read_integer(json_slice value, long long *number) {
  char digits[32];
  size_t length = (size_t)(value.end - value.start);
  if (length == 0 || length >= sizeof(digits)) {
    return false;
  }

  memcpy(digits, value.start, length);
  digits[length] = '\0';

  char *parsed_end;
  *number = strtoll(digits, &parsed_end, 10);
  return parsed_end != digits;
}

bool json_read_string(json_slice value, char *text, size_t capacity) {
  size_t length = (size_t)(value.end - value.start);
  if (length < 2 || value.start[0] != '"' || value.end[-1] != '"') {
    return false;
  }
  json_unescape(value.start + 1, value.end - 1, text, capacity);
  return true;
}
