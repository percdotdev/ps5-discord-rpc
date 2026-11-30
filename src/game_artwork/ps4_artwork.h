#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "dns/dns_policy.h"

#define PS4_ARTWORK_PATH_SIZE 128

/*
 * PS4 titles: Sony's title metadata service ("tmdb") publishes a JSON
 * document per title that links to its 512x512 icon.
 */
bool ps4_artwork_find_url(const char *title_id, dns_policy dns, char *url,
                           size_t capacity);

/* The signed path of a title's tmdb document (exposed for testing). */
void ps4_artwork_metadata_path(const char *title_id,
                               char path[PS4_ARTWORK_PATH_SIZE]);
