#pragma once

#include <stddef.h>

/*
 * Reads a whole file into a freshly allocated, NUL-terminated buffer.
 * Returns NULL if the file is missing, unreadable, empty or larger than
 * max_size. The caller frees the result.
 */
char *file_contents_read(const char *path, size_t max_size, size_t *size);
