#pragma once

#include "play_history/play_history_table.h"
#include "storage/data_directory.h"

#define PLAY_HISTORY_PATH DATA_DIRECTORY "/history.tsv"

/*
 * Which games were played on this console and for how long, kept across
 * restarts. The daemon loop reports what is running; the control panel
 * reads the list.
 */

/* Loads the saved history. Call once at start-up. */
void play_history_load(void);

/*
 * Reports the game that is running right now; an empty title ID means
 * none. Called every time the daemon checks, so the time between two
 * calls with the same game counts as time played.
 */
void play_history_note_running(const char *title_id, const char *name);

void play_history_read(play_history_table *table);
