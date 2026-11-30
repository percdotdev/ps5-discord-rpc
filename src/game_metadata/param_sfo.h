#pragma once

#include <stdbool.h>
#include <stddef.h>

/* Reads the TITLE entry from a PS4 param.sfo. */
bool param_sfo_read_title(const char *path, char *title, size_t capacity);
