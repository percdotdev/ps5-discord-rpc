#pragma once

/*
 * The daemon's main loop: keeps a gateway session alive (reconnecting
 * with backoff), mirrors the running game into the Discord presence and
 * applies settings changes as they are made. Never returns.
 */
void presence_daemon_run(void);
