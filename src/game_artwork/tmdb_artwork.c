#include "game_artwork/tmdb_artwork.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mbedtls/md.h>

#include "http_client/https_request.h"
#include "json/json_reader.h"

#define TMDB_HOST "tmdb.np.dl.playstation.net"
#define SHA1_SIZE 20
#define INSECURE_SCHEME "http://"

/* The well-known key every PS4 uses to sign tmdb document names. */
static const unsigned char tmdb_key[] = {
    0xF5, 0xDE, 0x66, 0xD2, 0x68, 0x0E, 0x25, 0x5B, 0x2D, 0xF7, 0x9E,
    0x74, 0xF8, 0x90, 0xEB, 0xF3, 0x49, 0x26, 0x2F, 0x61, 0x8B, 0xCA,
    0xE2, 0xA9, 0xAC, 0xCD, 0xEE, 0x51, 0x56, 0xCE, 0x8D, 0xF2, 0xCD,
    0xF2, 0xD4, 0x8C, 0x71, 0x17, 0x3C, 0xDC, 0x25, 0x94, 0x46, 0x5B,
    0x87, 0x40, 0x5D, 0x19, 0x7C, 0xF1, 0xAE, 0xD3, 0xB7, 0xE9, 0x67,
    0x1E, 0xEB, 0x56, 0xCA, 0x67, 0x53, 0xC2, 0xE6, 0xB0,
};

void tmdb_artwork_metadata_path(const char *title_id,
                               char path[TMDB_ARTWORK_PATH_SIZE]) {
  char document[32];
  unsigned char digest[SHA1_SIZE] = {0};
  char signature[SHA1_SIZE * 2 + 1];

  snprintf(document, sizeof(document), "%s_00", title_id);
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA1), tmdb_key,
                  sizeof(tmdb_key), (const unsigned char *)document,
                  strlen(document), digest);
  for (int i = 0; i < SHA1_SIZE; i++) {
    snprintf(signature + i * 2, 3, "%02X", digest[i]);
  }

  snprintf(path, TMDB_ARTWORK_PATH_SIZE, "/tmdb2/%s_%s/%s.json", document,
           signature, document);
}

/* Extracts icons[0].icon and upgrades it to https. */
static bool read_icon_url(const char *json, size_t length, char *url,
                          size_t capacity) {
  json_slice icons;
  json_slice first;
  json_slice icon;
  char found[256];

  if (!json_object_get(json_slice_of(json, length), "icons", &icons) ||
      !json_array_first(icons, &first) ||
      !json_object_get(first, "icon", &icon) ||
      !json_read_string(icon, found, sizeof(found))) {
    return false;
  }

  if (strncmp(found, INSECURE_SCHEME, strlen(INSECURE_SCHEME)) == 0) {
    snprintf(url, capacity, "https://%s", found + strlen(INSECURE_SCHEME));
  } else {
    snprintf(url, capacity, "%s", found);
  }
  return url[0] != '\0';
}

bool tmdb_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                           size_t capacity) {
  char path[TMDB_ARTWORK_PATH_SIZE];
  tmdb_artwork_metadata_path(title_id, path);

  https_request request = {.method = "GET", .host = TMDB_HOST, .path = path, .dns = dns};
  https_response *response = malloc(sizeof(*response));
  bool found = response && https_request_send(&request, response) == 0 &&
               response->status == 200 &&
               read_icon_url(response->body, response->body_length, url,
                             capacity);
  free(response);
  return found;
}
