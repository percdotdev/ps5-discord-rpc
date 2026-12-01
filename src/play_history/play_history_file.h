#pragma once

#include <stddef.h>

#include "play_history/play_history_table.h"

/*
 * The history is kept as text, one game per line, most recent first:
 * title ID, seconds played, last played and name, separated by tabs.
 */

/* Writes the table as text. Returns the length, or 0 if it does not fit. */
size_t play_history_file_format(const play_history_table *table, char *text,
                                size_t capacity);

/* Reads the text back; lines that make no sense are skipped. */
void play_history_file_parse(const char *text, play_history_table *table);
