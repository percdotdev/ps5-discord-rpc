#pragma once

#include <stdbool.h>

#include "game_detection/title_id.h"

#define SANDBOX_MOUNT_ROOT "/mnt/sandbox/pfsmnt"

/*
 * Looks for a mounted game image (<TITLE_ID>-app0) under the sandbox
 * mount root. Last-resort fallback.
 */
bool sandbox_mount_title_id(char title_id[TITLE_ID_SIZE]);
