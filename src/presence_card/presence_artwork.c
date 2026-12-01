#include "presence_card/presence_artwork.h"

#include <stdio.h>
#include <string.h>

#include "discord_api/application_icon.h"
#include "discord_api/external_asset.h"
#include "game_artwork/game_artwork.h"
#include "journal/journal.h"

static bool resolve_badge(presence_artwork *artwork, const config *settings) {
  if (strcmp(artwork->badge_application_id, settings->application_id) != 0) {
    snprintf(artwork->badge_application_id,
             sizeof(artwork->badge_application_id), "%s",
             settings->application_id);
    artwork->badge_attempted = false;
    artwork->badge[0] = '\0';
  }
  if (artwork->badge_attempted) {
    return false;
  }
  artwork->badge_attempted = true;

  char icon_url[256];
  return application_icon_find_url(settings->application_id, icon_url,
                                   sizeof(icon_url)) &&
         external_asset_register(settings->discord_token,
                                 settings->application_id, icon_url,
                                 artwork->badge, sizeof(artwork->badge));
}

static bool forget_cover_of_other_game(presence_artwork *artwork,
                                       const game_state *game) {
  if (strcmp(artwork->cover_title_id, game->title_id) == 0) {
    return false;
  }

  bool had_cover = artwork->cover[0] != '\0';
  memcpy(artwork->cover_title_id, game->title_id,
         sizeof(artwork->cover_title_id));
  artwork->cover_attempted = false;
  artwork->cover_url[0] = '\0';
  artwork->cover[0] = '\0';
  return had_cover;
}

static bool resolve_cover(presence_artwork *artwork, const config *settings,
                          const game_state *game) {
  /* A game shown by name alone has no title ID to look a cover up by. */
  if (!game->is_playing || game->title_id[0] == '\0' ||
      artwork->cover_attempted) {
    return false;
  }
  artwork->cover_attempted = true;

  dns_policy dns = settings->cover_art_public_dns ? DNS_PUBLIC_FALLBACK
                                                  : DNS_SYSTEM_ONLY;
  if (!game_artwork_find_url(game->title_id, dns, artwork->cover_url,
                             sizeof(artwork->cover_url))) {
    journal_info("artwork: no cover found for %s", game->title_id);
    artwork->cover_url[0] = '\0';
    return false;
  }

  bool registered = external_asset_register(
      settings->discord_token, settings->application_id, artwork->cover_url,
      artwork->cover, sizeof(artwork->cover));
  if (registered) {
    journal_info("artwork: cover ready for %s", game->title_id);
  }
  return registered;
}

bool presence_artwork_resolve(presence_artwork *artwork,
                              const config *settings, const game_state *game) {
  bool changed = forget_cover_of_other_game(artwork, game);

  if (!settings->show_cover_art) {
    bool had_artwork = artwork->badge[0] != '\0' || artwork->cover[0] != '\0';
    artwork->badge[0] = '\0';
    artwork->cover[0] = '\0';
    artwork->badge_attempted = false;
    artwork->cover_attempted = false;
    return changed || had_artwork;
  }

  /* Evaluate both: each lookup must run even if the other succeeded. */
  bool badge_changed = resolve_badge(artwork, settings);
  bool cover_changed = resolve_cover(artwork, settings, game);
  return changed || badge_changed || cover_changed;
}

void presence_artwork_retry_failed(presence_artwork *artwork) {
  if (artwork->badge[0] == '\0') {
    artwork->badge_attempted = false;
  }
  if (artwork->cover[0] == '\0') {
    artwork->cover_attempted = false;
  }
}
