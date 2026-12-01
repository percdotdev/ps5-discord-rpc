#include "check.h"
#include "play_history/play_history_file.h"
#include "play_history/play_history_table.h"

static void test_table(void) {
  static play_history_table table;
  memset(&table, 0, sizeof(table));

  play_history_table_add(&table, "PPSA00001", "First", 0, 100);
  play_history_table_add(&table, "CUSA00002", "Second", 30, 200);
  play_history_table_add(&table, "PPSA00001", "First", 5, 300);
  play_history_table_add(&table, "PPSA00001", "First, renamed", 5, 305);

  CHECK(table.count == 2);
  CHECK_TEXT(table.games[0].title_id, "PPSA00001");
  CHECK_TEXT(table.games[0].name, "First, renamed");
  CHECK(table.games[0].seconds_played == 10);
  CHECK(table.games[0].last_played_s == 305);
  CHECK_TEXT(table.games[1].title_id, "CUSA00002");
  CHECK(table.games[1].seconds_played == 30);
}

static void test_full_table(void) {
  static play_history_table table;
  memset(&table, 0, sizeof(table));

  for (int i = 0; i < PLAY_HISTORY_CAPACITY + 3; i++) {
    char title_id[TITLE_ID_SIZE];
    snprintf(title_id, sizeof(title_id), "CUSA%05d", i);
    play_history_table_add(&table, title_id, "Game", 1, i);
  }

  CHECK(table.count == PLAY_HISTORY_CAPACITY);
  CHECK_TEXT(table.games[0].title_id, "CUSA00042"); /* the newest */
  CHECK_TEXT(table.games[PLAY_HISTORY_CAPACITY - 1].title_id, "CUSA00003");
}

static void test_file(void) {
  static play_history_table table;
  static play_history_table read_back;
  char text[512];
  memset(&table, 0, sizeof(table));

  play_history_table_add(&table, "CUSA00002", "Second", 30, 200);
  play_history_table_add(&table, "PPSA00001", "ELDEN RING: Nightreign", 7262,
                         1764547200);

  size_t length = play_history_file_format(&table, text, sizeof(text));
  CHECK(length == strlen(text));
  CHECK_TEXT(text, "PPSA00001\t7262\t1764547200\tELDEN RING: Nightreign\n"
                   "CUSA00002\t30\t200\tSecond\n");

  play_history_file_parse(text, &read_back);
  CHECK(read_back.count == 2);
  CHECK_TEXT(read_back.games[0].name, "ELDEN RING: Nightreign");
  CHECK(read_back.games[0].seconds_played == 7262);
  CHECK(read_back.games[1].last_played_s == 200);

  /* Damaged lines are skipped, the rest is kept. */
  play_history_file_parse("garbage\n\nNPXS20001\t5\t5\tSettings\n"
                          "CUSA00002\t30\t200\tSecond\nPPSA00009\t-4\t1\tBad",
                          &read_back);
  CHECK(read_back.count == 1);
  CHECK_TEXT(read_back.games[0].title_id, "CUSA00002");

  CHECK(play_history_file_format(&table, text, 20) == 0);
}

void test_play_history(void) {
  test_table();
  test_full_table();
  test_file();
}
