/*
 * Host-side unit tests for the parts of the daemon that do not need a
 * console: parsing, payload building and protocol arithmetic.
 * Build and run with `make check`.
 */
#include "check.h"

int failed_checks = 0;

int main(void) {
  test_json();
  test_game_detection();
  test_game_metadata();
  test_websocket();
  test_discord_gateway();
  test_presence_card();
  test_dns();
  test_http_client();
  test_self_update();
  test_game_search();
  test_play_history();
  test_shown_game_choice();
  test_control_panel();

  if (failed_checks > 0) {
    printf("%d check(s) failed\n", failed_checks);
    return 1;
  }
  printf("all checks passed\n");
  return 0;
}
