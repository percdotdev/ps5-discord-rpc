#include "shown_game/hidden_titles.h"

#include <string.h>

/* The start of the title's entry in the list, or NULL. */
static const char *find(const char *list, const char *title_id) {
  size_t length = strlen(title_id);
  if (length == 0) {
    return NULL;
  }

  for (const char *entry = list; *entry;) {
    size_t entry_length = strcspn(entry, ",");
    if (entry_length == length && strncmp(entry, title_id, length) == 0) {
      return entry;
    }
    entry += entry_length;
    entry += *entry == ',';
  }
  return NULL;
}

bool hidden_titles_contain(const char *list, const char *title_id) {
  return find(list, title_id) != NULL;
}

static void take_out(char *list, char *entry, size_t length) {
  char *rest = entry + length;
  if (*rest == ',') {
    rest++;
  } else if (entry > list) {
    entry--; /* the last entry gives up the comma before it */
  }
  memmove(entry, rest, strlen(rest) + 1);
}

bool hidden_titles_set(char *list, size_t capacity, const char *title_id,
                       bool is_hidden) {
  char *entry = (char *)find(list, title_id);
  size_t length = strlen(title_id);

  if (!is_hidden) {
    if (entry) {
      take_out(list, entry, length);
    }
    return true;
  }
  if (entry) {
    return true;
  }

  size_t used = strlen(list);
  size_t separator = used > 0 ? 1 : 0;
  if (length == 0 || used + separator + length >= capacity) {
    return false;
  }
  if (separator) {
    list[used++] = ',';
  }
  memcpy(list + used, title_id, length + 1);
  return true;
}
