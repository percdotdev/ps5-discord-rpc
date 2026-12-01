#pragma once

#include <stddef.h>

#include "game_search/found_game.h"

/*
 * Reads the store's answer to a search. Keeps PS4 and PS5 games, one
 * entry per title (a game is listed once per edition), with the names
 * tidied, and puts the ones whose name matches the query best first.
 * Returns how many games were written.
 */
size_t store_search_answer_read(const char *json, size_t length,
                                const char *query, found_game *games,
                                size_t capacity);
