#include "presence_card/presence_text.h"

#include <stdio.h>
#include <string.h>

typedef struct {
  const char *placeholder;
  const char *value;
} substitution;

static const char *match(const char *cursor, const substitution *table,
                         size_t count, size_t *consumed) {
  for (size_t i = 0; i < count; i++) {
    size_t length = strlen(table[i].placeholder);
    if (strncmp(cursor, table[i].placeholder, length) == 0) {
      *consumed = length;
      return table[i].value;
    }
  }
  return NULL;
}

void presence_text_expand(const char *template_text, const game_state *game,
                          const char *firmware, char *text, size_t capacity) {
  const substitution table[] = {
      {"{game}", game->name},
      {"{title_id}", game->title_id},
      {"{platform}", "PlayStation 5"},
      /* A game shown by name alone has no title ID to tell its edition. */
      {"{edition}", game->title_id[0] == '\0' ||
                            title_id_is_ps5(game->title_id)
                        ? "PS5"
                        : "PS4"},
      {"{psversion}", firmware},
  };
  size_t used = 0;

  text[0] = '\0';
  for (const char *cursor = template_text; *cursor && used + 1 < capacity;) {
    size_t consumed = 1;
    const char *value =
        match(cursor, table, sizeof(table) / sizeof(table[0]), &consumed);

    if (value) {
      used += (size_t)snprintf(text + used, capacity - used, "%s", value);
      if (used >= capacity) {
        used = capacity - 1;
      }
    } else {
      text[used++] = *cursor;
      text[used] = '\0';
    }
    cursor += consumed;
  }
}
