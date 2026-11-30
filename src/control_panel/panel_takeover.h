#pragma once

#include <stdbool.h>

/*
 * Asks a copy of the daemon that is already running on this console to
 * stop, so that this copy can take its place. This is what makes "send
 * the payload again" work as a restart or an update.
 *
 * Returns true if the running copy agreed to stop.
 */
bool panel_takeover_request(int port);
