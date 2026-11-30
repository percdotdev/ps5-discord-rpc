#pragma once

#include <stdbool.h>

#include "config/config.h"
#include "game_watch/game_watch.h"

/*
 * The images for the presence card, as Discord asset references:
 * the game's cover and a PlayStation badge (the application's icon).
 * Looking them up needs the network, so results are remembered and each
 * lookup is attempted once per game. Zero-initialise before first use.
 */
typedef struct {
  char badge_application_id[24];
  bool badge_attempted;
  char badge[512];

  char cover_title_id[TITLE_ID_SIZE];
  bool cover_attempted;
  char cover_url[256]; /* the public URL behind the cover asset */
  char cover[512];
} presence_artwork;

/*
 * Looks up whatever is still missing for the given game. Returns true if
 * the available artwork changed, i.e. the presence should be re-sent.
 */
bool presence_artwork_resolve(presence_artwork *artwork,
                              const config *settings, const game_state *game);

/* Lets lookups that failed be attempted again (e.g. after a reconnect). */
void presence_artwork_retry_failed(presence_artwork *artwork);
