#include "json/json_scanner.h"

#include <stddef.h>
#include <string.h>

const char *json_skip_whitespace(const char *cursor, const char *end) {
  while (cursor < end && strchr(" \t\r\n", *cursor)) {
    cursor++;
  }
  return cursor < end ? cursor : NULL;
}

const char *json_skip_string(const char *cursor, const char *end) {
  if (cursor >= end || *cursor != '"') {
    return NULL;
  }
  for (cursor++; cursor < end; cursor++) {
    if (*cursor == '\\') {
      cursor++;
    } else if (*cursor == '"') {
      return cursor + 1;
    }
  }
  return NULL;
}

static const char *skip_container(const char *cursor, const char *end) {
  int depth = 0;

  while (cursor < end) {
    if (*cursor == '"') {
      cursor = json_skip_string(cursor, end);
      if (!cursor) {
        return NULL;
      }
      continue;
    }
    if (*cursor == '{' || *cursor == '[') {
      depth++;
    } else if (*cursor == '}' || *cursor == ']') {
      if (--depth == 0) {
        return cursor + 1;
      }
    }
    cursor++;
  }
  return NULL;
}

static const char *skip_scalar(const char *cursor, const char *end) {
  while (cursor < end && !strchr(",}] \t\r\n", *cursor)) {
    cursor++;
  }
  return cursor < end ? cursor : NULL;
}

const char *json_skip_value(const char *cursor, const char *end) {
  if (cursor >= end) {
    return NULL;
  }
  if (*cursor == '"') {
    return json_skip_string(cursor, end);
  }
  if (*cursor == '{' || *cursor == '[') {
    return skip_container(cursor, end);
  }
  return skip_scalar(cursor, end);
}
