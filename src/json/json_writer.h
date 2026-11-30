#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Appends JSON text to a caller-supplied buffer. The buffer is always
 * NUL-terminated; once it is full, further writes are dropped and
 * `overflowed` is set, so a truncated document is never sent by accident.
 */
typedef struct {
  char *text;
  size_t capacity;
  size_t length;
  bool overflowed;
} json_writer;

void json_writer_init(json_writer *writer, char *buffer, size_t capacity);

/* Appends text verbatim: punctuation, keys, literals. */
void json_write(json_writer *writer, const char *raw);

/* Appends a quoted, escaped string value. */
void json_write_string(json_writer *writer, const char *value);

void json_write_integer(json_writer *writer, long long value);

void json_write_boolean(json_writer *writer, bool value);
