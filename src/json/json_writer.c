#include "json/json_writer.h"

#include <stdio.h>
#include <string.h>

void json_writer_init(json_writer *writer, char *buffer, size_t capacity) {
  writer->text = buffer;
  writer->capacity = capacity;
  writer->length = 0;
  writer->overflowed = capacity == 0;
  if (capacity > 0) {
    buffer[0] = '\0';
  }
}

static void append(json_writer *writer, const char *bytes, size_t length) {
  if (writer->overflowed || writer->length + length >= writer->capacity) {
    writer->overflowed = true;
    return;
  }
  memcpy(writer->text + writer->length, bytes, length);
  writer->length += length;
  writer->text[writer->length] = '\0';
}

void json_write(json_writer *writer, const char *raw) {
  append(writer, raw, strlen(raw));
}

void json_write_string(json_writer *writer, const char *value) {
  append(writer, "\"", 1);

  for (; *value; value++) {
    unsigned char character = (unsigned char)*value;
    char escape[8];

    if (character == '"' || character == '\\') {
      escape[0] = '\\';
      escape[1] = (char)character;
      append(writer, escape, 2);
    } else if (character < 0x20) {
      snprintf(escape, sizeof(escape), "\\u%04x", character);
      append(writer, escape, 6);
    } else {
      append(writer, value, 1);
    }
  }

  append(writer, "\"", 1);
}

void json_write_integer(json_writer *writer, long long value) {
  char digits[24];
  snprintf(digits, sizeof(digits), "%lld", value);
  json_write(writer, digits);
}

void json_write_boolean(json_writer *writer, bool value) {
  json_write(writer, value ? "true" : "false");
}
