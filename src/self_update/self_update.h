#pragma once

/*
 * Keeps the daemon up to date through PS5 Payload Manager's Payload API:
 * the manager downloads and verifies the new version, then starts it, and
 * the new copy takes over from this one (see control_panel/panel_takeover).
 *
 * Everything runs on a background thread, because the manager can take
 * minutes to answer. Progress is published on the update board.
 */

/* Starts the background worker; it checks for updates now and then. */
void self_update_start(void);

/* Asks for a check against a freshly downloaded catalogue. */
void self_update_check_now(void);

/* Asks for the newer version to be installed and started. */
void self_update_install(void);
