#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Looks up the public icon of a Discord application (for the default
 * application this is the PlayStation logo) and reports its image URL.
 */
bool application_icon_find_url(const char *application_id, char *url,
                               size_t capacity);
