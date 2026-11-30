#include "check.h"
#include "game_detection/title_id.h"

void test_game_detection(void) {
  char title_id[TITLE_ID_SIZE] = "";

  CHECK(title_id_is_game("PPSA01234"));
  CHECK(title_id_is_game("CUSA00001"));
  CHECK(!title_id_is_game("NPXS40002")); /* system app */
  CHECK(!title_id_is_game("PPSA0123"));
  CHECK(!title_id_is_game("PPSA012345"));
  CHECK(!title_id_is_game("ppsa01234"));

  CHECK(title_id_is_ps5("PPSA01234"));
  CHECK(!title_id_is_ps5("CUSA00001"));

  CHECK(title_id_copy_game("CUSA12345-app0", title_id));
  CHECK_TEXT(title_id, "CUSA12345");
  CHECK(!title_id_copy_game("short", title_id));
  CHECK(!title_id_copy_game("NPXS40002-app0", title_id));
}
