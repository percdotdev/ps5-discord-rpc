#pragma once

#include <stdbool.h>

#include "game_detection/title_id.h"

/*
 * Finds the most recently started game process (eboot.bin) in the kernel
 * process table and reports its title ID. First fallback.
 */
bool game_process_title_id(char title_id[TITLE_ID_SIZE]);
