#include "discord_api/external_asset.h"

#include <stdio.h>
#include <stdlib.h>

#include "discord_api/discord_api.h"
#include "http_client/https_request.h"
#include "journal/journal.h"
#include "json/json_reader.h"
#include "json/json_writer.h"

#define ASSET_PREFIX "mp:"

/* The response is [{"url": "...", "external_asset_path": "external/..."}]. */
static bool read_asset_path(const https_response *response, char *asset,
                            size_t capacity) {
  json_slice first;
  json_slice path;
  char found[480];

  if (!json_array_first(json_slice_of(response->body, response->body_length),
                        &first) ||
      !json_object_get(first, "external_asset_path", &path) ||
      !json_read_string(path, found, sizeof(found)) || found[0] == '\0') {
    return false;
  }
  snprintf(asset, capacity, ASSET_PREFIX "%s", found);
  return true;
}

bool external_asset_register(const char *token, const char *application_id,
                             const char *image_url, char *asset,
                             size_t capacity) {
  char path[96];
  char body[512];
  json_writer json;

  snprintf(path, sizeof(path),
           DISCORD_API_BASE_PATH "/applications/%s/external-assets",
           application_id);
  json_writer_init(&json, body, sizeof(body));
  json_write(&json, "{\"urls\":[");
  json_write_string(&json, image_url);
  json_write(&json, "]}");

  https_request request = {.method = "POST",
                           .host = DISCORD_API_HOST,
                           .path = path,
                           .authorization = token,
                           .json_body = body};
  https_response *response = malloc(sizeof(*response));
  bool registered = false;

  if (json.overflowed || !response ||
      https_request_send(&request, response) != 0) {
    journal_error("artwork: could not reach Discord to register an image");
  } else if (response->status != 200) {
    journal_error("artwork: Discord refused the image (HTTP %d)",
                  response->status);
  } else {
    registered = read_asset_path(response, asset, capacity);
  }

  free(response);
  return registered;
}
