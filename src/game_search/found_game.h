#pragma once

#include "game_detection/title_id.h"

/* One game the PlayStation Store knows, as offered in the control panel. */
typedef struct {
  char title_id[TITLE_ID_SIZE];
  char name[128];
} found_game;
