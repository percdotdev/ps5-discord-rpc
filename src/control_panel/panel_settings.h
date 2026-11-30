#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Applies the settings a browser submitted as a JSON object. Fields that
 * are absent keep their current value, and an empty token keeps the
 * current token. The result is saved to config.ini and takes effect
 * immediately. On failure, problem says what was wrong.
 */
bool panel_settings_apply(const char *json, size_t length,
                          const char **problem);
