#include "game_watch/game_watch.h"

#include <string.h>

#include "clock/clock.h"
#include "game_detection/foreground_title.h"
#include "game_metadata/game_name.h"
#include "journal/journal.h"

bool game_watch_poll(game_watch *watch) {
  char title_id[TITLE_ID_SIZE] = "";
  bool is_playing = foreground_title_detect(title_id);
  game_state *game = &watch->game;

  if (watch->has_observed && strcmp(game->title_id, title_id) == 0) {
    return false;
  }

  memset(game, 0, sizeof(*game));
  watch->has_observed = true;
  game->is_playing = is_playing;
  game->since_ms = clock_unix_ms();
  memcpy(game->title_id, title_id, sizeof(game->title_id));

  if (is_playing) {
    game_name_resolve(title_id, game->name, sizeof(game->name));
    journal_info("now playing: %s (%s)", game->name, title_id);
  } else {
    journal_info("no game running");
  }
  return true;
}
