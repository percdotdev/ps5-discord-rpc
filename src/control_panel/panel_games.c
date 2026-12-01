#include "control_panel/panel_games.h"

#include <stdlib.h>

#include "config/config.h"
#include "control_panel/panel_exchange.h"
#include "json/json_writer.h"
#include "play_history/play_history.h"
#include "runtime_state/live_settings.h"
#include "shown_game/hidden_titles.h"

#define ANSWER_CAPACITY 16384

static void write_game(json_writer *json, const played_game *game,
                       bool is_hidden) {
  json_write(json, "{\"title_id\":");
  json_write_string(json, game->title_id);
  json_write(json, ",\"name\":");
  json_write_string(json, game->name);
  json_write(json, ",\"seconds_played\":");
  json_write_integer(json, game->seconds_played);
  json_write(json, ",\"last_played_s\":");
  json_write_integer(json, game->last_played_s);
  json_write(json, ",\"hidden\":");
  json_write_boolean(json, is_hidden);
  json_write(json, "}");
}

void panel_games_played(int client) {
  config settings;
  play_history_table *history = malloc(sizeof(*history));
  char *answer = malloc(ANSWER_CAPACITY);
  if (!history || !answer) {
    free(answer);
    free(history);
    panel_respond_json(client, 500, "{\"error\":\"Out of memory.\"}");
    return;
  }

  play_history_read(history);
  live_settings_read(&settings);

  json_writer json;
  json_writer_init(&json, answer, ANSWER_CAPACITY);
  json_write(&json, "{\"games\":[");
  for (size_t i = 0; i < history->count; i++) {
    const played_game *game = &history->games[i];
    json_write(&json, i == 0 ? "" : ",");
    write_game(&json, game,
               hidden_titles_contain(settings.hidden_titles, game->title_id));
  }
  json_write(&json, "]}");

  if (json.overflowed) {
    panel_respond_json(client, 500, "{\"error\":\"The list is too long.\"}");
  } else {
    panel_respond_json(client, 200, answer);
  }
  free(answer);
  free(history);
}
