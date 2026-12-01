#include "game_search/store_search.h"

#include <stdio.h>
#include <stdlib.h>

#include "game_search/store_search_answer.h"
#include "http_client/https_request.h"
#include "http_client/url_escape.h"

#define STORE_HOST "store.playstation.com"
#define SEARCH_PATH "/store/api/chihiro/00_09_000/tumbler/US/en/999/"
#define SEARCH_OPTIONS "?size=30&suggested_size=0&top_category=downloadable_game"

/* Thirty listings with all their store details come to about 170 KB. */
#define ANSWER_CAPACITY (384 * 1024)

int store_search_find(const char *query, dns_policy dns, found_game *games,
                      size_t capacity) {
  char escaped[256];
  char path[384];
  if (!url_escape(query, escaped, sizeof(escaped))) {
    return -1;
  }
  snprintf(path, sizeof(path), SEARCH_PATH "%s" SEARCH_OPTIONS, escaped);

  char *answer = malloc(ANSWER_CAPACITY);
  if (!answer) {
    return -1;
  }

  https_request request = {
      .method = "GET", .host = STORE_HOST, .path = path, .dns = dns};
  int status = 0;
  long length = https_request_fetch(&request, &status, answer, ANSWER_CAPACITY);
  int found = -1;
  if (length >= 0 && status == 200) {
    found = (int)store_search_answer_read(answer, (size_t)length, query, games,
                                          capacity);
  }

  free(answer);
  return found;
}
