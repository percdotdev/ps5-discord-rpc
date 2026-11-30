#pragma once

#include <stddef.h>

#include "game_watch/game_watch.h"

/*
 * Fills in the placeholders of a user-written line:
 *   {game}      the game's name
 *   {title_id}  e.g. PPSA01234
 *   {platform}  "PlayStation 5"
 *   {edition}   "PS5" or "PS4", depending on the game
 * Unknown placeholders are kept as written.
 */
void presence_text_expand(const char *template_text, const game_state *game,
                          char *text, size_t capacity);
