#include "play_history/play_history_table.h"

#include <stdio.h>
#include <string.h>

/* Where the game sits in the table, or `count` if it is not there. */
static size_t find(const play_history_table *table, const char *title_id) {
  size_t index = 0;
  while (index < table->count &&
         strcmp(table->games[index].title_id, title_id) != 0) {
    index++;
  }
  return index;
}

void play_history_table_add(play_history_table *table, const char *title_id,
                            const char *name, long long seconds,
                            long long now_s) {
  played_game game = {0};
  size_t index = find(table, title_id);

  if (index < table->count) {
    game = table->games[index];
  } else {
    snprintf(game.title_id, sizeof(game.title_id), "%s", title_id);
    if (table->count < PLAY_HISTORY_CAPACITY) {
      table->count++;
    }
    index = table->count - 1; /* a full table loses its last game */
  }

  snprintf(game.name, sizeof(game.name), "%s", name);
  game.seconds_played += seconds;
  game.last_played_s = now_s;

  memmove(&table->games[1], &table->games[0], index * sizeof(game));
  table->games[0] = game;
}
