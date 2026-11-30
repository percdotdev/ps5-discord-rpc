#pragma once

#include <stddef.h>

/*
 * Append-only daemon log at /data/ps5-discord-rpc/rpc.log.
 * Safe to call from any thread. The file is rotated to rpc.log.1 once it
 * grows past a fixed size, so it never grows without bound.
 */
void journal_write(const char *level, const char *format, ...)
    __attribute__((format(printf, 2, 3)));

/*
 * Copies the most recent log lines (at most capacity - 1 bytes, starting
 * at a line boundary) into text. Returns the number of bytes copied.
 */
size_t journal_read_recent(char *text, size_t capacity);

#define journal_info(...) journal_write("INFO", __VA_ARGS__)
#define journal_error(...) journal_write("ERROR", __VA_ARGS__)
