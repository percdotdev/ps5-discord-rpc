#include "daemon/presence_daemon.h"

#include <stdbool.h>
#include <string.h>

#include "clock/clock.h"
#include "console_info/firmware_version.h"
#include "game_watch/game_watch.h"
#include "presence_card/presence_artwork.h"
#include "presence_card/presence_composer.h"
#include "presence_card/rich_card_guard.h"
#include "discord_gateway/gateway_session.h"
#include "discord_gateway/reconnect_backoff.h"
#include "journal/journal.h"
#include "network_watch/network_watch.h"
#include "play_history/play_history.h"
#include "runtime_state/live_settings.h"
#include "runtime_state/status_board.h"
#include "shown_game/shown_game.h"
#include "toast/toast.h"

#define GATEWAY_WAIT_MS 1000
#define SETTINGS_CHECK_INTERVAL_MS 500
#define NETWORK_SETTLE_MS 1000 /* let a waking network stack find its feet */

typedef enum {
  SESSION_LOST,
  SESSION_REJECTED,
  SESSION_TOKEN_CHANGED,
  SESSION_NETWORK_CHANGED, /* the connection belonged to the old network */
} session_end;

typedef struct {
  config settings;
  unsigned settings_generation;
  game_watch watch; /* what is running */
  shown_game shown; /* what the card is about */
  presence_artwork artwork;
  rich_card_guard rich_card;
  reconnect_backoff backoff;
  bool has_announced_connection;
  unsigned network_generation; /* the network the session was opened on */
  char firmware[FIRMWARE_VERSION_SIZE];
} presence_daemon;

static void load_settings(presence_daemon *daemon) {
  daemon->settings_generation = live_settings_generation();
  live_settings_read(&daemon->settings);
  rich_card_guard_reset(&daemon->rich_card);
}

static bool settings_changed(const presence_daemon *daemon) {
  return live_settings_generation() != daemon->settings_generation;
}

static bool network_changed(const presence_daemon *daemon) {
  return network_watch_generation() != daemon->network_generation;
}

/*
 * Sleeps up to duration_ms before reconnecting. Returns early if the
 * settings change, or if the network comes back or moves: there is no
 * point waiting out the back-off once the console is online again.
 */
static void wait_to_reconnect(presence_daemon *daemon, long long duration_ms) {
  long long deadline = clock_monotonic_ms() + duration_ms;
  while (!settings_changed(daemon) && clock_monotonic_ms() < deadline) {
    if (network_changed(daemon) && network_watch_is_up()) {
      journal_info("the network is back, reconnecting to Discord now");
      reconnect_backoff_reset(&daemon->backoff);
      return;
    }
    clock_sleep_ms(SETTINGS_CHECK_INTERVAL_MS);
  }
}

static void wait_until_settings_change(const presence_daemon *daemon) {
  while (!settings_changed(daemon)) {
    clock_sleep_ms(SETTINGS_CHECK_INTERVAL_MS);
  }
}

/* Returns true if the card is now about a different game. */
static bool choose_shown_game(presence_daemon *daemon) {
  if (!shown_game_update(&daemon->shown, &daemon->settings,
                         &daemon->watch.game, clock_unix_ms())) {
    return false;
  }
  if (shown_game_is_picked(&daemon->settings)) {
    journal_info("showing %s, picked in the control panel",
                 daemon->shown.game.name);
  } else if (daemon->watch.game.is_playing && !daemon->shown.game.is_playing) {
    journal_info("%s is hidden, showing the Home Screen",
                 daemon->watch.game.title_id);
  }
  return true;
}

/* Returns true if the card is now about a different game. */
static bool poll_game(presence_daemon *daemon) {
  const game_state *running = &daemon->watch.game;

  if (game_watch_poll(&daemon->watch)) {
    status_board_set_game(running->is_playing, running->title_id,
                          running->name);
  }
  play_history_note_running(running->title_id, running->name);
  return choose_shown_game(daemon);
}

/* Composes the card for the current game and sends it. */
static int publish(presence_daemon *daemon, gateway_session *session) {
  presence shown;
  bool rich = rich_card_guard_allows(&daemon->rich_card);

  presence_compose(&daemon->settings, &daemon->shown.game, &daemon->artwork,
                   daemon->firmware, rich, &shown);
  if (gateway_session_show(session, &shown) != 0) {
    return -1;
  }
  if (rich) {
    rich_card_guard_note_sent(&daemon->rich_card);
  }

  bool shows_cover = daemon->artwork.cover[0] != '\0' &&
                     strcmp(shown.large_image, daemon->artwork.cover) == 0;
  status_board_set_presence(&shown);
  status_board_set_cover_url(shows_cover ? daemon->artwork.cover_url : "");
  return 0;
}

static void on_session_ready(presence_daemon *daemon) {
  reconnect_backoff_reset(&daemon->backoff);
  status_board_set_link(LINK_CONNECTED);

  if (!daemon->has_announced_connection) {
    daemon->has_announced_connection = true;
    toast_show("Discord RPC: connected to Discord");
  }
}

/* Runs one gateway session until it ends; returns why it ended. */
static session_end run_session(presence_daemon *daemon,
                               gateway_session *session) {
  long long next_poll_at = 0;
  bool was_ready = false;
  bool publish_due = true;  /* the full card goes out once we are ready */
  bool artwork_due = true;

  for (;;) {
    gateway_status status = gateway_session_process(session, GATEWAY_WAIT_MS);
    if (status != GATEWAY_ALIVE) {
      return status == GATEWAY_REJECTED ? SESSION_REJECTED : SESSION_LOST;
    }
    if (network_changed(daemon)) {
      return SESSION_NETWORK_CHANGED;
    }

    if (settings_changed(daemon)) {
      char previous_token[sizeof(daemon->settings.discord_token)];
      strcpy(previous_token, daemon->settings.discord_token);
      load_settings(daemon);
      if (strcmp(previous_token, daemon->settings.discord_token) != 0) {
        return SESSION_TOKEN_CHANGED;
      }
      journal_info("settings changed, updating the card");
      choose_shown_game(daemon);
      publish_due = true;
      artwork_due = true;
    }

    if (!gateway_session_is_ready(session)) {
      continue;
    }
    if (!was_ready) {
      was_ready = true;
      on_session_ready(daemon);
    }

    if (clock_monotonic_ms() >= next_poll_at) {
      next_poll_at =
          clock_monotonic_ms() + daemon->settings.poll_interval_sec * 1000LL;
      if (poll_game(daemon)) {
        publish_due = true;
        artwork_due = true;
      }
    }

    /* The card goes out right away; artwork follows once it is found. */
    if (publish_due) {
      publish_due = false;
      if (publish(daemon, session) != 0) {
        return SESSION_LOST;
      }
    }
    if (artwork_due && rich_card_guard_allows(&daemon->rich_card)) {
      artwork_due = false;
      publish_due = presence_artwork_resolve(
          &daemon->artwork, &daemon->settings, &daemon->shown.game);
    }
  }
}

static gateway_session *open_session(presence_daemon *daemon) {
  presence plain_card;

  status_board_set_link(LINK_CONNECTING);
  daemon->network_generation = network_watch_generation();
  poll_game(daemon);
  presence_artwork_retry_failed(&daemon->artwork);
  rich_card_guard_begin_session(&daemon->rich_card);

  /* Identify carries only the plain card; details follow after login. */
  presence_compose(&daemon->settings, &daemon->shown.game, &daemon->artwork,
                   daemon->firmware, false, &plain_card);
  status_board_set_presence(&plain_card);
  return gateway_session_open(daemon->settings.discord_token, &plain_card);
}

static void on_token_rejected(presence_daemon *daemon) {
  status_board_set_link(LINK_TOKEN_REJECTED);
  journal_error("Discord rejected the token - waiting for a new one");
  toast_show("Discord RPC: Discord rejected the token - update it in the "
             "control panel");
  wait_until_settings_change(daemon);
  reconnect_backoff_reset(&daemon->backoff);
}

static void on_session_lost(presence_daemon *daemon) {
  rich_card_guard_note_disconnect(&daemon->rich_card);
  bool is_offline = !network_watch_is_up();
  status_board_set_link(is_offline ? LINK_OFFLINE : LINK_RECONNECTING);

  int delay_sec = reconnect_backoff_next_delay_sec(&daemon->backoff);
  if (is_offline) {
    journal_info("no network; reconnecting to Discord as soon as it is "
                 "back (at most %d s)", delay_sec);
  } else {
    journal_info("reconnecting to Discord in %d s", delay_sec);
  }
  wait_to_reconnect(daemon, delay_sec * 1000LL);
}

/*
 * Rest Mode or a new address: the old connection is dead even if it has
 * not noticed yet, so a new one is opened straight away.
 */
static void on_network_changed(presence_daemon *daemon) {
  rich_card_guard_note_disconnect(&daemon->rich_card);
  reconnect_backoff_reset(&daemon->backoff);
  if (!network_watch_is_up()) {
    on_session_lost(daemon);
    return;
  }
  status_board_set_link(LINK_RECONNECTING);
  journal_info("the network changed, reconnecting to Discord");
  clock_sleep_ms(NETWORK_SETTLE_MS);
}

void presence_daemon_run(void) {
  static presence_daemon daemon;
  firmware_version_describe(daemon.firmware);
  load_settings(&daemon);

  for (;;) {
    if (settings_changed(&daemon)) {
      load_settings(&daemon);
    }
    if (!config_has_token(&daemon.settings)) {
      status_board_set_link(LINK_NEEDS_TOKEN);
      wait_until_settings_change(&daemon);
      continue;
    }

    gateway_session *session = open_session(&daemon);
    session_end end = session ? run_session(&daemon, session) : SESSION_LOST;
    gateway_session_close(session);

    if (end == SESSION_REJECTED) {
      on_token_rejected(&daemon);
    } else if (end == SESSION_LOST) {
      on_session_lost(&daemon);
    } else if (end == SESSION_NETWORK_CHANGED) {
      on_network_changed(&daemon);
    }
  }
}
