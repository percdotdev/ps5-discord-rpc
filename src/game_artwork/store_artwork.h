#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "dns/dns_policy.h"

/*
 * The PlayStation Store serves a cover image per title ID. Covers nearly
 * every PS5 title and many PS4 ones. The URL is only reported if a store
 * really has an image for the title.
 */
bool store_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                            size_t capacity);
