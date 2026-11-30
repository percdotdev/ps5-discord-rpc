#include "discord_api/application_icon.h"

#include <stdio.h>
#include <stdlib.h>

#include "discord_api/discord_api.h"
#include "http_client/https_request.h"
#include "json/json_reader.h"

static bool read_icon_hash(const https_response *response, char *hash,
                           size_t capacity) {
  json_slice icon;
  return json_object_get(
             json_slice_of(response->body, response->body_length), "icon",
             &icon) &&
         json_read_string(icon, hash, capacity) && hash[0] != '\0';
}

bool application_icon_find_url(const char *application_id, char *url,
                               size_t capacity) {
  char path[96];
  char hash[64];
  snprintf(path, sizeof(path), DISCORD_API_BASE_PATH "/applications/%s/rpc",
           application_id);

  https_request request = {
      .method = "GET", .host = DISCORD_API_HOST, .path = path};
  https_response *response = malloc(sizeof(*response));
  bool found = response && https_request_send(&request, response) == 0 &&
               response->status == 200 &&
               read_icon_hash(response, hash, sizeof(hash));
  free(response);

  if (found) {
    snprintf(url, capacity, DISCORD_CDN_URL "/app-icons/%s/%s.png?size=256",
             application_id, hash);
  }
  return found;
}
