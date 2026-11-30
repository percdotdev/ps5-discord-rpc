#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Reads the game name from a PS5 param.json, preferring the en-US
 * titleName and falling back to the title's defaultLanguage.
 */
bool param_json_read_title(const char *path, char *title, size_t capacity);
