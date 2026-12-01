#include "play_history/play_history_file.h"

#include <stdio.h>
#include <string.h>

size_t play_history_file_format(const play_history_table *table, char *text,
                                size_t capacity) {
  size_t length = 0;

  text[0] = '\0';
  for (size_t i = 0; i < table->count; i++) {
    const played_game *game = &table->games[i];
    int written = snprintf(text + length, capacity - length,
                           "%s\t%lld\t%lld\t%s\n", game->title_id,
                           game->seconds_played, game->last_played_s,
                           game->name);
    if (written < 0 || length + (size_t)written >= capacity) {
      text[0] = '\0';
      return 0;
    }
    length += (size_t)written;
  }
  return length;
}

void play_history_file_parse(const char *text, play_history_table *table) {
  memset(table, 0, sizeof(*table));

  for (const char *line = text; line && *line;) {
    played_game game = {0};
    int fields = sscanf(line, "%15[^\t\n]\t%lld\t%lld\t%127[^\n]",
                        game.title_id, &game.seconds_played,
                        &game.last_played_s, game.name);

    if (fields == 4 && title_id_is_game(game.title_id) &&
        game.seconds_played >= 0 && table->count < PLAY_HISTORY_CAPACITY) {
      table->games[table->count++] = game;
    }

    line = strchr(line, '\n');
    if (line) {
      line++;
    }
  }
}
