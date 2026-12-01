#pragma once

/*
 * The game lists the page offers: store search results to show on the
 * card, and the games played on this console.
 */

/* Answers GET /api/games/search?q=...; asks the PlayStation Store. */
void panel_games_search(int client, const char *query);

/* Answers GET /api/games/played with the play history. */
void panel_games_played(int client);
