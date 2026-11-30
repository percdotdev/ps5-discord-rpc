#include "check.h"
#include "game_metadata/param_json.h"
#include "game_metadata/param_sfo.h"

#define TEMP_FILE "game_metadata_test.tmp"

static void write_file(const void *bytes, size_t size) {
  FILE *file = fopen(TEMP_FILE, "wb");
  fwrite(bytes, 1, size, file);
  fclose(file);
}

static void write_text(const char *text) { write_file(text, strlen(text)); }

static void test_param_json(void) {
  char title[64];

  write_text("{\"titleId\":\"PPSA01234\",\"localizedParameters\":{"
             "\"defaultLanguage\":\"ja-JP\","
             "\"ja-JP\":{\"titleName\":\"Nihongo\"},"
             "\"en-US\":{\"titleName\":\"Astro\\u2122 Bot\"}}}");
  CHECK(param_json_read_title(TEMP_FILE, title, sizeof(title)));
  CHECK_TEXT(title, "Astro\xE2\x84\xA2 Bot");

  write_text("\xEF\xBB\xBF{\"localizedParameters\":{"
             "\"defaultLanguage\":\"fr-FR\","
             "\"fr-FR\":{\"titleName\":\"Le Jeu\"}}}");
  CHECK(param_json_read_title(TEMP_FILE, title, sizeof(title)));
  CHECK_TEXT(title, "Le Jeu");

  write_text("{\"titleName\":\"Plain\"}");
  CHECK(param_json_read_title(TEMP_FILE, title, sizeof(title)));
  CHECK_TEXT(title, "Plain");

  write_text("{\"titleId\":\"PPSA01234\"}");
  CHECK(!param_json_read_title(TEMP_FILE, title, sizeof(title)));
  CHECK(!param_json_read_title("does-not-exist.json", title, sizeof(title)));
}

static void test_param_sfo(void) {
  /* Two entries: CATEGORY="gd", TITLE="Bloodborne". */
  static const unsigned char sfo[] = {
      0x00, 'P', 'S', 'F', 0x01, 0x01, 0x00, 0x00, /* magic, version   */
      0x34, 0, 0, 0, 0x44, 0, 0, 0, 2, 0, 0, 0,    /* tables, count    */
      0x00, 0, 0x04, 0x02, 3, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0,   /* CATEGORY */
      0x09, 0, 0x04, 0x02, 11, 0, 0, 0, 12, 0, 0, 0, 4, 0, 0, 0, /* TITLE    */
      'C', 'A', 'T', 'E', 'G', 'O', 'R', 'Y', 0,
      'T', 'I', 'T', 'L', 'E', 0, 0,
      'g', 'd', 0, 0,
      'B', 'l', 'o', 'o', 'd', 'b', 'o', 'r', 'n', 'e', 0, 0,
  };
  char title[64];

  write_file(sfo, sizeof(sfo));
  CHECK(param_sfo_read_title(TEMP_FILE, title, sizeof(title)));
  CHECK_TEXT(title, "Bloodborne");

  write_file(sfo, sizeof(sfo) - 8); /* data table cut short */
  CHECK(!param_sfo_read_title(TEMP_FILE, title, sizeof(title)));

  write_text("not an sfo file at all, just text");
  CHECK(!param_sfo_read_title(TEMP_FILE, title, sizeof(title)));
}

void test_game_metadata(void) {
  test_param_json();
  test_param_sfo();
  remove(TEMP_FILE);
}
