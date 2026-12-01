#include "game_search/store_search_answer.h"

#include <ctype.h>
#include <string.h>

#include "game_search/game_title.h"
#include "json/json_reader.h"

#define CONTENT_ID_SIZE 64
#define PS4_TITLE_PREFIX "CUSA"

typedef enum {
  STARTS_WITH_QUERY,
  CONTAINS_QUERY,
  MATCHED_LOOSELY,
  RANK_COUNT,
} match_rank;

/* "UP0700-PPSA04610_00-ELDENRING0000000" carries the title ID. */
static bool read_game(json_slice product, found_game *game) {
  char content_id[CONTENT_ID_SIZE];
  json_slice value;

  if (!json_object_get(product, "id", &value) ||
      !json_read_string(value, content_id, sizeof(content_id))) {
    return false;
  }
  const char *dash = strchr(content_id, '-');
  if (!dash || !title_id_copy_game(dash + 1, game->title_id) ||
      (!title_id_is_ps5(game->title_id) &&
       strncmp(game->title_id, PS4_TITLE_PREFIX, 4) != 0)) {
    return false;
  }

  if (!json_object_get(product, "name", &value) ||
      !json_read_string(value, game->name, sizeof(game->name))) {
    return false;
  }
  game_title_tidy(game->name);
  return game->name[0] != '\0';
}

/* Editions of one game share its title ID; the plainest name is shortest. */
static void keep(const found_game *game, found_game *games, size_t *count,
                 size_t capacity) {
  for (size_t i = 0; i < *count; i++) {
    if (strcmp(games[i].title_id, game->title_id) == 0) {
      if (strlen(game->name) < strlen(games[i].name)) {
        games[i] = *game;
      }
      return;
    }
  }
  if (*count < capacity) {
    games[(*count)++] = *game;
  }
}

static bool starts_with(const char *text, const char *prefix) {
  for (; *prefix; text++, prefix++) {
    if (tolower((unsigned char)*text) != tolower((unsigned char)*prefix)) {
      return false;
    }
  }
  return true;
}

static match_rank rank_of(const char *name, const char *query) {
  if (starts_with(name, query)) {
    return STARTS_WITH_QUERY;
  }
  for (const char *cursor = name; *cursor; cursor++) {
    if (starts_with(cursor, query)) {
      return CONTAINS_QUERY;
    }
  }
  return MATCHED_LOOSELY;
}

/* Moves the game at `from` up to `to`, keeping the others in order. */
static void move_up(found_game *games, size_t from, size_t to) {
  found_game moved = games[from];
  memmove(&games[to + 1], &games[to], (from - to) * sizeof(*games));
  games[to] = moved;
}

/* Best matches first; within a rank the store's order is kept. */
static void sort_by_match(found_game *games, size_t count, const char *query) {
  size_t sorted = 0;

  for (int rank = 0; rank < RANK_COUNT; rank++) {
    for (size_t i = sorted; i < count; i++) {
      if ((int)rank_of(games[i].name, query) == rank) {
        move_up(games, i, sorted++);
      }
    }
  }
}

size_t store_search_answer_read(const char *json, size_t length,
                                const char *query, found_game *games,
                                size_t capacity) {
  json_slice products;
  json_slice product;
  size_t count = 0;

  if (!json_object_get(json_slice_of(json, length), "links", &products) ||
      !json_array_first(products, &product)) {
    return 0;
  }

  do {
    found_game game;
    if (read_game(product, &game)) {
      keep(&game, games, &count, capacity);
    }
  } while (json_array_next(products, product, &product));

  sort_by_match(games, count, query);
  return count;
}
