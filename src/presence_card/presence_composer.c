#include "presence_card/presence_composer.h"

#include <stdio.h>
#include <string.h>

#include "presence_card/presence_text.h"

#define CONSOLE_NAME "PlayStation 5"
#define COPY_TEXT(field, value) snprintf(field, sizeof(field), "%s", value)

static void add_text_lines(const config *settings, const game_state *game,
                           const char *firmware, presence *shown) {
  if (!game->is_playing) {
    return;
  }
  presence_text_expand(settings->details_text, game, firmware, shown->details,
                       sizeof(shown->details));
  presence_text_expand(settings->state_text, game, firmware, shown->state,
                       sizeof(shown->state));
}

static void add_images(const game_state *game, const presence_artwork *artwork,
                       presence *shown) {
  bool has_cover = game->is_playing && artwork->cover[0] != '\0' &&
                   strcmp(artwork->cover_title_id, game->title_id) == 0;

  if (has_cover) {
    COPY_TEXT(shown->large_image, artwork->cover);
    COPY_TEXT(shown->large_text, game->name);
    COPY_TEXT(shown->small_image, artwork->badge);
    COPY_TEXT(shown->small_text, CONSOLE_NAME);
  } else {
    COPY_TEXT(shown->large_image, artwork->badge);
    COPY_TEXT(shown->large_text, CONSOLE_NAME);
  }
}

void presence_compose(const config *settings, const game_state *game,
                      const presence_artwork *artwork, const char *firmware,
                      bool rich, presence *shown) {
  memset(shown, 0, sizeof(*shown));

  const char *name = game->is_playing ? game->name : settings->idle_status;
  shown->has_activity = name[0] != '\0' && !settings->sharing_paused;
  if (!shown->has_activity) {
    return;
  }

  COPY_TEXT(shown->activity_name, name);
  shown->has_start_time = settings->show_elapsed_time;
  shown->started_at_ms = game->since_ms;

  if (rich) {
    COPY_TEXT(shown->application_id, settings->application_id);
    add_text_lines(settings, game, firmware, shown);
    add_images(game, artwork, shown);
  }
}
