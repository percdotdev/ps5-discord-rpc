#include "check.h"
#include "presence_card/presence_composer.h"
#include "presence_card/presence_text.h"

static const game_state playing = {.is_playing = true,
                                   .title_id = "CUSA00473",
                                   .name = "LittleBigPlanet 3",
                                   .since_ms = 1700000000000LL};
static const game_state idle = {.since_ms = 1700000005000LL};

static config test_settings(void) {
  config settings = {.poll_interval_sec = 5,
                     .show_elapsed_time = true,
                     .show_cover_art = true,
                     .application_id = "42",
                     .idle_status = "PS5 Home Screen",
                     .details_text = "Playing on {platform}",
                     .state_text = "{edition} game"};
  return settings;
}

static void test_text(void) {
  char text[64];
  char tiny[8];
  game_state ps5_game = {.is_playing = true, .title_id = "PPSA01284"};

  presence_text_expand("{game} [{title_id}] on {platform}", &playing, text,
                       sizeof(text));
  CHECK_TEXT(text, "LittleBigPlanet 3 [CUSA00473] on PlayStation 5");

  presence_text_expand("{edition}/{unknown}/{", &playing, text, sizeof(text));
  CHECK_TEXT(text, "PS4/{unknown}/{");
  presence_text_expand("{edition}", &ps5_game, text, sizeof(text));
  CHECK_TEXT(text, "PS5");

  presence_text_expand("{game}{game}", &playing, tiny, sizeof(tiny));
  CHECK(strlen(tiny) == sizeof(tiny) - 1);
  presence_text_expand("", &playing, text, sizeof(text));
  CHECK_TEXT(text, "");
}

static void test_plain_card(void) {
  config settings = test_settings();
  presence_artwork artwork = {.cover_title_id = "CUSA00473",
                              .cover = "mp:cover",
                              .badge = "mp:badge"};
  presence shown;

  presence_compose(&settings, &playing, &artwork, false, &shown);
  CHECK(shown.has_activity && shown.has_start_time);
  CHECK_TEXT(shown.activity_name, "LittleBigPlanet 3");
  CHECK(shown.started_at_ms == 1700000000000LL);
  CHECK_TEXT(shown.application_id, "");
  CHECK_TEXT(shown.details, "");
  CHECK_TEXT(shown.large_image, "");
}

static void test_rich_card(void) {
  config settings = test_settings();
  presence_artwork artwork = {.cover_title_id = "CUSA00473",
                              .cover = "mp:cover",
                              .badge = "mp:badge"};
  presence shown;

  presence_compose(&settings, &playing, &artwork, true, &shown);
  CHECK_TEXT(shown.application_id, "42");
  CHECK_TEXT(shown.details, "Playing on PlayStation 5");
  CHECK_TEXT(shown.state, "PS4 game");
  CHECK_TEXT(shown.large_image, "mp:cover");
  CHECK_TEXT(shown.large_text, "LittleBigPlanet 3");
  CHECK_TEXT(shown.small_image, "mp:badge");

  /* A cover that belongs to another game is never shown. */
  strcpy(artwork.cover_title_id, "PPSA01284");
  presence_compose(&settings, &playing, &artwork, true, &shown);
  CHECK_TEXT(shown.large_image, "mp:badge");
  CHECK_TEXT(shown.small_image, "");
}

static void test_idle_card(void) {
  config settings = test_settings();
  presence_artwork artwork = {.badge = "mp:badge"};
  presence shown;

  presence_compose(&settings, &idle, &artwork, true, &shown);
  CHECK(shown.has_activity);
  CHECK_TEXT(shown.activity_name, "PS5 Home Screen");
  CHECK_TEXT(shown.details, "");
  CHECK_TEXT(shown.large_image, "mp:badge");

  settings.idle_status[0] = '\0';
  presence_compose(&settings, &idle, &artwork, true, &shown);
  CHECK(!shown.has_activity);
}

void test_presence_card(void) {
  test_text();
  test_plain_card();
  test_rich_card();
  test_idle_card();
}
