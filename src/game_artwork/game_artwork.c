#include "game_artwork/game_artwork.h"

#include "game_artwork/ps4_artwork.h"
#include "game_artwork/ps5_artwork.h"
#include "game_detection/title_id.h"

bool game_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                           size_t capacity) {
  if (title_id_is_ps5(title_id)) {
    return ps5_artwork_find_url(title_id, dns, url, capacity);
  }
  return ps4_artwork_find_url(title_id, dns, url, capacity);
}
