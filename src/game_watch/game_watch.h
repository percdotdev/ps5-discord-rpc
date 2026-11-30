#pragma once

#include <stdbool.h>

#include "game_detection/title_id.h"

/* The game that is running, or the lack of one. */
typedef struct {
  bool is_playing;
  char title_id[TITLE_ID_SIZE]; /* empty while on the Home Screen */
  char name[128];               /* empty while on the Home Screen */
  long long since_ms;           /* when this state began (Unix epoch) */
} game_state;

/*
 * Remembers which game was last seen running, so the daemon only talks to
 * Discord when that changes. Zero-initialise before first use.
 */
typedef struct {
  bool has_observed;
  game_state game;
} game_watch;

/*
 * Checks what is running now and updates watch->game. Returns true if it
 * differs from the previous check (always true the first time).
 */
bool game_watch_poll(game_watch *watch);
