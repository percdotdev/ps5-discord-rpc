#pragma once

#include <stdio.h>
#include <string.h>

/* Tiny assertion helpers for the host-side unit tests. */
extern int failed_checks;

#define CHECK(condition)                                              \
  do {                                                                \
    if (!(condition)) {                                               \
      failed_checks++;                                                \
      printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);     \
    }                                                                 \
  } while (0)

#define CHECK_TEXT(actual, expected)                                  \
  do {                                                                \
    if (strcmp((actual), (expected)) != 0) {                          \
      failed_checks++;                                                \
      printf("FAIL %s:%d: got \"%s\", expected \"%s\"\n", __FILE__,   \
             __LINE__, (actual), (expected));                         \
    }                                                                 \
  } while (0)

void test_json(void);
void test_game_detection(void);
void test_game_metadata(void);
void test_websocket(void);
void test_discord_gateway(void);
void test_presence_card(void);
void test_dns(void);
void test_http_client(void);
void test_self_update(void);
void test_game_search(void);
void test_play_history(void);
void test_shown_game_choice(void);
void test_control_panel(void);
