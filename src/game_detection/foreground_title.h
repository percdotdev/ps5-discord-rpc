#pragma once

#include <stdbool.h>

#include "game_detection/title_id.h"

/*
 * Reports the title ID of the game that is currently running, trying each
 * detection method in order of reliability. Returns false when no game is
 * running (the console is on the Home Screen).
 */
bool foreground_title_detect(char title_id[TITLE_ID_SIZE]);
