#include "game_detection/title_id.h"

#include <string.h>

#define SYSTEM_APP_PREFIX "NPXS"
#define PS5_TITLE_PREFIX "PPSA"

static bool has_title_id_shape(const char *text) {
  for (int i = 0; i < 4; i++) {
    if (text[i] < 'A' || text[i] > 'Z') {
      return false;
    }
  }
  for (int i = 4; i < TITLE_ID_LENGTH; i++) {
    if (text[i] < '0' || text[i] > '9') {
      return false;
    }
  }
  return true;
}

bool title_id_is_game(const char *title_id) {
  return strlen(title_id) == TITLE_ID_LENGTH && has_title_id_shape(title_id) &&
         strncmp(title_id, SYSTEM_APP_PREFIX, 4) != 0;
}

bool title_id_is_ps5(const char *title_id) {
  return strncmp(title_id, PS5_TITLE_PREFIX, 4) == 0;
}

bool title_id_copy_game(const char *text, char title_id[TITLE_ID_SIZE]) {
  if (strnlen(text, TITLE_ID_LENGTH) < TITLE_ID_LENGTH) {
    return false;
  }

  char candidate[TITLE_ID_SIZE] = {0};
  memcpy(candidate, text, TITLE_ID_LENGTH);
  if (!title_id_is_game(candidate)) {
    return false;
  }

  memcpy(title_id, candidate, TITLE_ID_SIZE);
  return true;
}
