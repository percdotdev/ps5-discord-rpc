#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * The games the owner does not want on their profile, kept as a
 * comma-separated list of title IDs ("CUSA01234,PPSA05678").
 */
bool hidden_titles_contain(const char *list, const char *title_id);

/*
 * Adds the title to the list or takes it out. Returns false if the list
 * has no room for one more.
 */
bool hidden_titles_set(char *list, size_t capacity, const char *title_id,
                       bool is_hidden);
