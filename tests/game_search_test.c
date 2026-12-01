#include "check.h"
#include "game_search/game_title.h"
#include "game_search/store_search_answer.h"

static void check_tidy(const char *listed, const char *expected) {
  char name[128];
  snprintf(name, sizeof(name), "%s", listed);
  game_title_tidy(name);
  CHECK_TEXT(name, expected);
}

static void test_tidy(void) {
  check_tidy("ELDEN RING PS4 & PS5", "ELDEN RING");
  check_tidy("Grand Theft Auto V (PS4\xE2\x84\xA2 & PS5\xE2\x84\xA2)",
             "Grand Theft Auto V");
  check_tidy("Grand Theft Auto Online (PlayStation\xC2\xAE" "5)",
             "Grand Theft Auto Online");
  check_tidy("Call of Duty\xC2\xAE: Black Ops 6", "Call of Duty: Black Ops 6");
  check_tidy("Sackboy: A Big Adventure PS4 & PS5", "Sackboy: A Big Adventure");
  check_tidy("Yakuza 0 (Director's Cut)", "Yakuza 0 (Director's Cut)");
  check_tidy("PS5", "PS5");
  check_tidy("", "");
}

#define LISTING(id, name) "{\"bucket\":\"games\",\"id\":\"" id "\",\"name\":\"" name "\"}"

static void test_answer(void) {
  static const char answer[] =
      "{\"age_limit\":0,\"links\":["
      LISTING("UP1004-NPUB31154_00-GTAVDIGITALDOWNL", "Grand Theft Auto V") ","
      LISTING("UP0700-PPSA25380_00-ERSLDX0000000000",
              "ELDEN RING NIGHTREIGN Deluxe Edition PS4 & PS5") ","
      LISTING("UP0700-PPSA25380_00-ERSL000000000000",
              "ELDEN RING NIGHTREIGN PS4 & PS5") ","
      LISTING("EP0700-CUSA18880_00-0000000000000000",
              "Tales of ELDEN RING fans") ","
      LISTING("UP0700-PPSA04610_00-ELDENRINGDX00001",
              "ELDEN RING Shadow of the Erdtree Deluxe Edition PS4 & PS5") ","
      LISTING("UP0700-PPSA04610_00-ELDENRING0000000", "ELDEN RING PS4 & PS5") ","
      LISTING("UP0001-CUSA00001_00-0000000000000000", "Ring Fit") ","
      LISTING("broken", "No title ID")
      "],\"size\":8}";
  found_game games[8];

  size_t count = store_search_answer_read(answer, strlen(answer), "elden ring",
                                          games, 8);
  CHECK(count == 4);
  /* Names that start with the query lead, in the store's order. */
  CHECK_TEXT(games[0].title_id, "PPSA25380");
  CHECK_TEXT(games[0].name, "ELDEN RING NIGHTREIGN");
  CHECK_TEXT(games[1].title_id, "PPSA04610");
  CHECK_TEXT(games[1].name, "ELDEN RING");
  CHECK_TEXT(games[2].name, "Tales of ELDEN RING fans");
  CHECK_TEXT(games[3].name, "Ring Fit");

  /* No more than the caller has room for. */
  CHECK(store_search_answer_read(answer, strlen(answer), "x", games, 2) == 2);

  CHECK(store_search_answer_read("{\"links\":[]}", 12, "x", games, 8) == 0);
  CHECK(store_search_answer_read("<html>", 6, "x", games, 8) == 0);
  /* An answer cut off mid-way holds nothing usable. */
  CHECK(store_search_answer_read(answer, 80, "x", games, 8) == 0);
}

void test_game_search(void) {
  test_tidy();
  test_answer();
}
