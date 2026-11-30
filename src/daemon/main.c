#include <signal.h>
#include <stdio.h>

#include "clock/clock.h"
#include "config/config.h"
#include "control_panel/panel_address.h"
#include "control_panel/panel_server.h"
#include "daemon/presence_daemon.h"
#include "journal/journal.h"
#include "runtime_state/live_settings.h"
#include "runtime_state/status_board.h"
#include "storage/data_directory.h"
#include "toast/toast.h"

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

int main(void) {
  config settings;

  signal(SIGPIPE, SIG_IGN); /* a dropped connection must not kill us */
  data_directory_ensure();
  journal_info("daemon started");

  if (config_load(&settings) == CONFIG_UNREADABLE) {
    journal_error("cannot read or create " CONFIG_PATH);
    toast_show("Discord RPC: cannot read or create " CONFIG_PATH);
    return 1;
  }

  live_settings_init(&settings);
  status_board_init(clock_unix_ms());

  int panel = panel_server_start(settings.web_port);
  if (panel == PANEL_SERVER_PORT_BUSY) {
    journal_error("another copy is already running, exiting");
    toast_show("Discord RPC: already running");
    return 1;
  }
  announce(&settings, panel == 0);

  presence_daemon_run();
  return 0;
}
