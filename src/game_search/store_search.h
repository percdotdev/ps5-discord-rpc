#pragma once

#include <stddef.h>

#include "dns/dns_policy.h"
#include "game_search/found_game.h"

#define STORE_SEARCH_MAX_GAMES 24

/*
 * Searches the PlayStation Store for games by name. Needs the network
 * and can take a few seconds. Returns how many games were found, or -1
 * if the store could not be reached.
 */
int store_search_find(const char *query, dns_policy dns, found_game *games,
                      size_t capacity);
