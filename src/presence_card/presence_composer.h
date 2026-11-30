#pragma once

#include <stdbool.h>

#include "config/config.h"
#include "game_watch/game_watch.h"
#include "presence_card/presence_artwork.h"
#include "discord_gateway/presence.h"

/*
 * Decides what the Discord card says for the current game and settings.
 *
 * With `rich` false only the title and timer are filled in: the plain
 * card that works on any account. With `rich` true the card also gets
 * the configured text lines and the artwork.
 */
void presence_compose(const config *settings, const game_state *game,
                      const presence_artwork *artwork, const char *firmware,
                      bool rich, presence *shown);
