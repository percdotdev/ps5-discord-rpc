#include "game_artwork/game_artwork.h"

#include "game_artwork/store_artwork.h"
#include "game_artwork/tmdb_artwork.h"
#include "game_detection/title_id.h"

bool game_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                           size_t capacity) {
  /* The title database only knows PS4 titles; the store knows both. */
  if (!title_id_is_ps5(title_id) &&
      tmdb_artwork_find_url(title_id, dns, url, capacity)) {
    return true;
  }
  return store_artwork_find_url(title_id, dns, url, capacity);
}
