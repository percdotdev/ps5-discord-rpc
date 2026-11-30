#pragma once

#include <stddef.h>

/*
 * Resolves a title ID to its human-readable game name using the game's
 * param.json (PS5) or param.sfo (PS4). Falls back to the title ID itself
 * when no metadata can be read, so the result is never empty.
 */
void game_name_resolve(const char *title_id, char *name, size_t capacity);
