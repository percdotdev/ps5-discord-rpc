#include "shown_game/shown_game.h"

#include <stdio.h>
#include <string.h>

#include "shown_game/hidden_titles.h"

#define COPY_TEXT(field, value) snprintf(field, sizeof(field), "%s", value)

bool shown_game_is_picked(const config *settings) {
  return settings->picked_game_name[0] != '\0';
}

static void choose(const config *settings, const game_state *running,
                   long long now_ms, game_state *chosen) {
  memset(chosen, 0, sizeof(*chosen));

  if (shown_game_is_picked(settings)) {
    chosen->is_playing = true;
    chosen->since_ms = now_ms;
    COPY_TEXT(chosen->title_id, settings->picked_game_title_id);
    COPY_TEXT(chosen->name, settings->picked_game_name);
  } else if (running->is_playing &&
             hidden_titles_contain(settings->hidden_titles,
                                   running->title_id)) {
    chosen->since_ms = running->since_ms;
  } else {
    *chosen = *running;
  }
}

static bool is_same_game(const game_state *one, const game_state *other) {
  return one->is_playing == other->is_playing &&
         strcmp(one->title_id, other->title_id) == 0 &&
         strcmp(one->name, other->name) == 0;
}

bool shown_game_update(shown_game *shown, const config *settings,
                       const game_state *running, long long now_ms) {
  game_state chosen;
  choose(settings, running, now_ms, &chosen);

  if (shown->has_decided && is_same_game(&shown->game, &chosen)) {
    return false;
  }
  shown->has_decided = true;
  shown->game = chosen;
  return true;
}
