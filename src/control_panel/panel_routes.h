#pragma once

#include "control_panel/panel_exchange.h"

/*
 * Answers one request:
 *   GET  /              the panel page
 *   GET  /api/status    connection, card and settings as JSON
 *   POST /api/settings  save settings
 *   GET  /api/log       the most recent log lines
 *   POST /api/update/check    look for a newer version
 *   POST /api/update/install  install it and restart
 *   POST /api/shutdown  stop the daemon (accepted from the console only)
 */
void panel_routes_handle(int client, const panel_request *request);
