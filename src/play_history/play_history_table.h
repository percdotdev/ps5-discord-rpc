#pragma once

#include <stddef.h>

#include "game_detection/title_id.h"

#define PLAY_HISTORY_CAPACITY 40

/* One game that has been played on this console while the daemon ran. */
typedef struct {
  char title_id[TITLE_ID_SIZE];
  char name[128];
  long long seconds_played;
  long long last_played_s; /* Unix epoch, seconds */
} played_game;

/* The games played, most recently played first. */
typedef struct {
  played_game games[PLAY_HISTORY_CAPACITY];
  size_t count;
} play_history_table;

/*
 * Notes that a game was being played at `now_s` and adds `seconds` to its
 * total. The game moves to the front; when the table is full, the game
 * played longest ago is forgotten.
 */
void play_history_table_add(play_history_table *table, const char *title_id,
                            const char *name, long long seconds,
                            long long now_s);
