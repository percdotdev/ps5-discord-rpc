#include "check.h"
#include "shown_game/hidden_titles.h"
#include "shown_game/shown_game.h"

static void test_hidden_titles(void) {
  char list[30] = "";

  CHECK(!hidden_titles_contain(list, "CUSA00001"));
  CHECK(hidden_titles_set(list, sizeof(list), "CUSA00001", true));
  CHECK(hidden_titles_set(list, sizeof(list), "PPSA00002", true));
  CHECK(hidden_titles_set(list, sizeof(list), "CUSA00001", true)); /* again */
  CHECK_TEXT(list, "CUSA00001,PPSA00002");
  CHECK(hidden_titles_contain(list, "PPSA00002"));
  CHECK(!hidden_titles_contain(list, "PPSA0000"));
  CHECK(!hidden_titles_contain(list, ""));

  CHECK(hidden_titles_set(list, sizeof(list), "CUSA00003", true));
  CHECK(!hidden_titles_set(list, sizeof(list), "CUSA00004", true)); /* full */
  CHECK_TEXT(list, "CUSA00001,PPSA00002,CUSA00003");

  CHECK(hidden_titles_set(list, sizeof(list), "PPSA00002", false));
  CHECK_TEXT(list, "CUSA00001,CUSA00003");
  CHECK(hidden_titles_set(list, sizeof(list), "CUSA00003", false));
  CHECK_TEXT(list, "CUSA00001");
  CHECK(hidden_titles_set(list, sizeof(list), "CUSA00009", false)); /* absent */
  CHECK(hidden_titles_set(list, sizeof(list), "CUSA00001", false));
  CHECK_TEXT(list, "");
}

static void test_shown_game(void) {
  config settings;
  shown_game shown = {0};
  game_state running = {.is_playing = true, .since_ms = 1000};
  game_state home = {.since_ms = 9000};
  memset(&settings, 0, sizeof(settings));
  strcpy(running.title_id, "CUSA00001");
  strcpy(running.name, "Real Game");

  /* Nothing chosen: the running game, with its own start time. */
  CHECK(shown_game_update(&shown, &settings, &running, 5000));
  CHECK_TEXT(shown.game.name, "Real Game");
  CHECK(shown.game.since_ms == 1000);
  CHECK(!shown_game_update(&shown, &settings, &running, 6000));

  /* A picked game replaces it and counts from when it was picked. */
  strcpy(settings.picked_game_name, "ELDEN RING");
  strcpy(settings.picked_game_title_id, "PPSA04610");
  CHECK(shown_game_is_picked(&settings));
  CHECK(shown_game_update(&shown, &settings, &running, 7000));
  CHECK(shown.game.is_playing);
  CHECK_TEXT(shown.game.title_id, "PPSA04610");
  CHECK(shown.game.since_ms == 7000);

  /* It stays, with the same start, whatever really runs. */
  CHECK(!shown_game_update(&shown, &settings, &home, 8000));
  CHECK(shown.game.since_ms == 7000);

  /* Ending the pick brings the real state back. */
  settings.picked_game_name[0] = '\0';
  CHECK(shown_game_update(&shown, &settings, &running, 9000));
  CHECK(shown.game.since_ms == 1000);

  /* A hidden game looks like the Home Screen. */
  strcpy(settings.hidden_titles, "PPSA00007,CUSA00001");
  CHECK(shown_game_update(&shown, &settings, &running, 9500));
  CHECK(!shown.game.is_playing);
  CHECK_TEXT(shown.game.name, "");
  CHECK_TEXT(shown.game.title_id, "");
}

void test_shown_game_choice(void) {
  test_hidden_titles();
  test_shown_game();
}
