#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "dns/dns_policy.h"

/*
 * Finds a public URL for a game's cover art from PlayStation's own
 * servers, so Discord can display it. Needs network access and can take
 * a few seconds.
 */
bool game_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                           size_t capacity);
