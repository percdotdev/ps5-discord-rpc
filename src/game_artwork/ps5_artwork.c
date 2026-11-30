#include "game_artwork/ps5_artwork.h"

#include <stdio.h>
#include <stdlib.h>

#include "http_client/https_request.h"

#define STORE_HOST "store.playstation.com"
#define STORE_IMAGE_PATH                                              \
  "/store/api/chihiro/00_09_000/titlecontainer/US/en/999/%s_00/image" \
  "?w=512&h=512"

bool ps5_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                           size_t capacity) {
  char path[160];
  snprintf(path, sizeof(path), STORE_IMAGE_PATH, title_id);

  https_request request = {.method = "GET", .host = STORE_HOST, .path = path, .dns = dns};
  https_response *response = malloc(sizeof(*response));
  bool found = response && https_request_send(&request, response) == 0 &&
               response->status == 200;
  free(response);

  if (found) {
    snprintf(url, capacity, "https://" STORE_HOST "%s", path);
  }
  return found;
}
