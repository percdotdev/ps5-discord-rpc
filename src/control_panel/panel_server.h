#pragma once

/*
 * The control panel: a small web page served from the console so the
 * daemon can be set up and watched from any browser on the home network.
 *
 * Starts the server on its own thread. Returns 0 on success,
 * PANEL_SERVER_PORT_BUSY if something already listens on the port (most
 * likely another copy of this daemon), or -1 on any other failure.
 */
#define PANEL_SERVER_PORT_BUSY (-2)

int panel_server_start(int port);
