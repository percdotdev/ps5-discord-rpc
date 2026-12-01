#include "game_search/game_title.h"

#include <stdbool.h>
#include <string.h>

/* UTF-8 for the trademark and registered signs. */
static const char *const signs[] = {"\xE2\x84\xA2", "\xC2\xAE"};

static const char *const platform_tails[] = {" PS4 & PS5", " PS5 & PS4",
                                             " PS5", " PS4"};

static void remove_all(char *name, const char *sign) {
  size_t length = strlen(sign);
  for (char *found = strstr(name, sign); found; found = strstr(found, sign)) {
    memmove(found, found + length, strlen(found + length) + 1);
  }
}

static void trim_end(char *name) {
  size_t length = strlen(name);
  while (length > 0 && name[length - 1] == ' ') {
    name[--length] = '\0';
  }
}

static bool names_a_platform(const char *text) {
  return strstr(text, "PS4") || strstr(text, "PS5") ||
         strstr(text, "PlayStation");
}

/* "(PS4 & PS5)" or "(PlayStation5)" at the very end. */
static bool drop_platform_brackets(char *name) {
  size_t length = strlen(name);
  char *open = strrchr(name, '(');
  if (length == 0 || name[length - 1] != ')' || !open || open == name ||
      !names_a_platform(open)) {
    return false;
  }
  *open = '\0';
  return true;
}

static bool drop_platform_tail(char *name) {
  size_t length = strlen(name);
  size_t count = sizeof(platform_tails) / sizeof(platform_tails[0]);

  for (size_t i = 0; i < count; i++) {
    size_t tail = strlen(platform_tails[i]);
    if (length > tail && strcmp(name + length - tail, platform_tails[i]) == 0) {
      name[length - tail] = '\0';
      return true;
    }
  }
  return false;
}

void game_title_tidy(char *name) {
  for (size_t i = 0; i < sizeof(signs) / sizeof(signs[0]); i++) {
    remove_all(name, signs[i]);
  }

  trim_end(name);
  while (drop_platform_brackets(name) || drop_platform_tail(name)) {
    trim_end(name);
  }
}
