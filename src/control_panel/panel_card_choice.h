#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Applies the quick choices made next to the card preview, sent as JSON.
 * Each request carries one of:
 *   {"paused": true}                               pause or resume sharing
 *   {"picked_name": "...", "picked_title_id": ""}  show another game;
 *                                                  an empty name ends it
 *   {"hidden_title_id": "...", "hidden": true}     hide or unhide a game
 * They take effect at once and are saved. On failure, *problem is a
 * sentence the page can show.
 */
bool panel_card_choice_apply(const char *json, size_t length,
                             const char **problem);
