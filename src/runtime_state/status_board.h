#pragma once

#include <stdbool.h>

#include "discord_gateway/presence.h"

/*
 * What the daemon is doing right now, published by the daemon loop and
 * read by the control panel.
 */
typedef enum {
  LINK_STARTING,
  LINK_NEEDS_TOKEN,
  LINK_CONNECTING,
  LINK_CONNECTED,
  LINK_RECONNECTING,
  LINK_TOKEN_REJECTED,
  LINK_OFFLINE, /* the console has no network; waiting for it */
} link_state;

typedef struct {
  link_state link;
  bool is_playing;
  char title_id[16];     /* the game that is really running */
  char game_name[128];
  char cover_url[256];   /* public image URL, empty if none was found */
  presence shown;        /* what is on the Discord profile */
  long long started_at_ms; /* when the daemon started */
  char firmware[16];       /* console firmware, e.g. "13.60" */
} status_snapshot;

void status_board_init(long long started_at_ms, const char *firmware);
void status_board_set_link(link_state link);
void status_board_set_game(bool is_playing, const char *title_id,
                           const char *name);
void status_board_set_cover_url(const char *cover_url);
void status_board_set_presence(const presence *shown);
void status_board_read(status_snapshot *snapshot);

/* Short machine-readable name, e.g. "connected". */
const char *link_state_name(link_state link);
