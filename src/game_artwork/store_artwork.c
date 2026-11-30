#include "game_artwork/store_artwork.h"

#include <stdio.h>
#include <stdlib.h>

#include "http_client/https_request.h"

#define STORE_HOST "store.playstation.com"
#define STORE_IMAGE_PATH                                           \
  "/store/api/chihiro/00_09_000/titlecontainer/%s/999/%s_00/image" \
  "?w=512&h=512"

/*
 * A title ID is only known to the stores of the region it was released
 * in, so each regional store is asked in turn: Americas, Europe, Oceania,
 * Japan, Asia and Korea.
 */
static const char *const store_regions[] = {"US/en", "GB/en", "AU/en",
                                            "JP/ja", "HK/en", "KR/ko"};

static bool store_has_image(const char *path, dns_policy dns) {
  https_request request = {
      .method = "GET", .host = STORE_HOST, .path = path, .dns = dns};
  https_response *response = malloc(sizeof(*response));
  bool found = response && https_request_send(&request, response) == 0 &&
               response->status == 200;
  free(response);
  return found;
}

bool store_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                            size_t capacity) {
  size_t count = sizeof(store_regions) / sizeof(store_regions[0]);

  for (size_t i = 0; i < count; i++) {
    char path[160];
    snprintf(path, sizeof(path), STORE_IMAGE_PATH, store_regions[i], title_id);

    if (store_has_image(path, dns)) {
      snprintf(url, capacity, "https://" STORE_HOST "%s", path);
      return true;
    }
  }
  return false;
}
