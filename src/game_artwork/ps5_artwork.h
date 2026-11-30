#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "dns/dns_policy.h"

/*
 * PS5 titles: the PlayStation Store serves a cover image per title ID.
 * The URL is only reported if the store really has an image for it.
 */
bool ps5_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                           size_t capacity);
