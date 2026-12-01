#pragma once

#include <stdbool.h>

#include "config/config.h"
#include "game_watch/game_watch.h"

/*
 * The game the Discord card is about. Usually that is the game that is
 * running, but the owner can pick another game to show in its place, and
 * can hide games: a hidden game looks like the Home Screen.
 * Zero-initialise before first use.
 */
typedef struct {
  bool has_decided;
  game_state game;
} shown_game;

/* True while the owner's picked game stands in for the running one. */
bool shown_game_is_picked(const config *settings);

/*
 * Works out what to show from the settings and the running game. Returns
 * true if that differs from last time (always true the first time). A
 * picked game counts its time from the moment it was first shown.
 */
bool shown_game_update(shown_game *shown, const config *settings,
                       const game_state *running, long long now_ms);
