#pragma once

#include <stdbool.h>

#define TITLE_ID_LENGTH 9
#define TITLE_ID_SIZE 16

/*
 * True for IDs of installed games such as PPSA01234 (PS5) or CUSA01234
 * (PS4). System applications (NPXS...) are not games.
 */
bool title_id_is_game(const char *title_id);

/* True for native PS5 titles (PPSA...); other game IDs are PS4 titles. */
bool title_id_is_ps5(const char *title_id);

/* Copies the 9-character ID at the start of text, if it is a game ID. */
bool title_id_copy_game(const char *text, char title_id[TITLE_ID_SIZE]);
