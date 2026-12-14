#include <signal.h>
#include <stdio.h>

#include "clock/clock.h"
#include "config/config.h"
#include "console_info/firmware_version.h"
#include "control_panel/panel_address.h"
#include "control_panel/panel_server.h"
#include "control_panel/panel_takeover.h"
#include "daemon/presence_daemon.h"
#include "journal/journal.h"
#include "network_watch/network_watch.h"
#include "play_history/play_history.h"
#include "runtime_state/live_settings.h"
#include "runtime_state/status_board.h"
#include "self_update/self_update.h"
#include "storage/data_directory.h"
#include "toast/toast.h"

#define TAKEOVER_ATTEMPTS 10
#define TAKEOVER_RETRY_MS 500

/* Tells the user where the control panel is, if it could be started. */
static void announce(const config *settings, bool panel_is_up) {
  char panel_url[64] = "";
  bool has_url = panel_is_up && panel_address_describe(settings->web_port,
                                                       panel_url,
                                                       sizeof(panel_url));
  if (has_url) {
    journal_info("control panel: %s", panel_url);
  }

  if (!config_has_token(settings)) {
    journal_error("no discord_token set in " CONFIG_PATH);
    if (has_url) {
      toast_show("Discord RPC: open %s in a browser to add your token",
                 panel_url);
    } else {
      toast_show("Discord RPC: add your discord_token to " CONFIG_PATH);
    }
  } else if (has_url) {
    toast_show("Discord RPC: started - settings at %s", panel_url);
  } else {
    toast_show("Discord RPC: started");
  }
}

/*
 * Starts the control panel. If a copy of the daemon already holds the
 * port, that copy is asked to stop and this one takes its place, so
 * sending the payload again restarts (or updates) the daemon.
 */
static int start_panel(int port) {
  int panel = panel_server_start(port);
  if (panel != PANEL_SERVER_PORT_BUSY || !panel_takeover_request(port)) {
    return panel;
  }

  journal_info("replacing the copy that was already running");
  for (int attempt = 0;
       attempt < TAKEOVER_ATTEMPTS && panel == PANEL_SERVER_PORT_BUSY;
       attempt++) {
    clock_sleep_ms(TAKEOVER_RETRY_MS);
    panel = panel_server_start(port);
  }
  return panel;
}

int main(void) {
  config settings;
  char firmware[FIRMWARE_VERSION_SIZE];

  signal(SIGPIPE, SIG_IGN); /* a dropped connection must not kill us */
  data_directory_ensure();
  journal_info("daemon started");

  if (config_load(&settings) == CONFIG_UNREADABLE) {
    journal_error("cannot read or create " CONFIG_PATH);
    toast_show("Discord RPC: cannot read or create " CONFIG_PATH);
    return 1;
  }

  firmware_version_describe(firmware);
  live_settings_init(&settings);
  status_board_init(clock_unix_ms(), firmware);
  play_history_load();
  network_watch_start();

  int panel = start_panel(settings.web_port);
  if (panel == PANEL_SERVER_PORT_BUSY) {
    journal_error("port %d is in use by something that will not stop",
                  settings.web_port);
    toast_show("Discord RPC: already running, restart the console to "
               "replace it");
    return 1;
  }
  announce(&settings, panel == 0);
  self_update_start();

  presence_daemon_run();
  return 0;
}
