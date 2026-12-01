#include "control_panel/panel_games.h"

#include <stdlib.h>
#include <string.h>

#include "config/config.h"
#include "control_panel/panel_exchange.h"
#include "control_panel/panel_query.h"
#include "game_search/store_search.h"
#include "journal/journal.h"
#include "json/json_writer.h"
#include "play_history/play_history.h"
#include "runtime_state/live_settings.h"
#include "shown_game/hidden_titles.h"

#define SHORTEST_QUERY 2
#define ANSWER_CAPACITY 16384

static void write_game(json_writer *json, bool is_first, const char *title_id,
                       const char *name) {
  json_write(json, is_first ? "{\"title_id\":" : ",{\"title_id\":");
  json_write_string(json, title_id);
  json_write(json, ",\"name\":");
  json_write_string(json, name);
}

static void respond(int client, const json_writer *json) {
  if (json->overflowed) {
    panel_respond_json(client, 500, "{\"error\":\"The list is too long.\"}");
  } else {
    panel_respond_json(client, 200, json->text);
  }
}

void panel_games_search(int client, const char *query) {
  char wanted[96];
  config settings;
  found_game *games = calloc(STORE_SEARCH_MAX_GAMES, sizeof(*games));
  char *answer = malloc(ANSWER_CAPACITY);

  panel_query_read(query, "q", wanted, sizeof(wanted));
  live_settings_read(&settings);
  dns_policy dns = settings.cover_art_public_dns ? DNS_PUBLIC_FALLBACK
                                                 : DNS_SYSTEM_ONLY;

  int found = -1;
  if (strlen(wanted) < SHORTEST_QUERY) {
    found = 0; /* too little to search for is not an error */
  } else if (games && answer) {
    found = store_search_find(wanted, dns, games, STORE_SEARCH_MAX_GAMES);
  }

  if (found < 0) {
    journal_error("game search: the PlayStation Store did not answer");
    panel_respond_json(client, 502,
                       "{\"error\":\"The console could not reach the "
                       "PlayStation Store.\"}");
  } else {
    json_writer json;
    json_writer_init(&json, answer, ANSWER_CAPACITY);
    json_write(&json, "{\"games\":[");
    for (int i = 0; i < found; i++) {
      write_game(&json, i == 0, games[i].title_id, games[i].name);
      json_write(&json, "}");
    }
    json_write(&json, "]}");
    respond(client, &json);
  }

  free(answer);
  free(games);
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
    write_game(&json, i == 0, game->title_id, game->name);
    json_write(&json, ",\"seconds_played\":");
    json_write_integer(&json, game->seconds_played);
    json_write(&json, ",\"last_played_s\":");
    json_write_integer(&json, game->last_played_s);
    json_write(&json, ",\"hidden\":");
    json_write_boolean(&json, hidden_titles_contain(settings.hidden_titles,
                                                    game->title_id));
    json_write(&json, "}");
  }
  json_write(&json, "]}");
  respond(client, &json);

  free(answer);
  free(history);
}
