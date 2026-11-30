#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Writes the JSON the panel page polls: connection state, the card that
 * is on the Discord profile, and the current settings. The token itself
 * is never included, only whether one is set and its last characters.
 * Returns false if the buffer is too small.
 */
bool panel_status_write(char *json, size_t capacity);
