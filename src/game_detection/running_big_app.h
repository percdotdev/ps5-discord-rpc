#pragma once

#include <stdbool.h>

#include "game_detection/title_id.h"

/*
 * Asks the system service which "big app" (game) is running.
 * This is the primary, most direct detection method.
 */
bool running_big_app_title_id(char title_id[TITLE_ID_SIZE]);
