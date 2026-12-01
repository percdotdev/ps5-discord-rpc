#include "control_panel/panel_routes.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "control_panel/panel_card_choice.h"
#include "control_panel/panel_games.h"
#include "control_panel/panel_page.h"
#include "control_panel/panel_settings.h"
#include "control_panel/panel_status.h"
#include "journal/journal.h"
#include "json/json_writer.h"
#include "self_update/self_update.h"

#define STATUS_CAPACITY 6144
#define LOG_CAPACITY 8192

static bool is(const panel_request *request, const char *method,
               const char *path) {
  return strcmp(request->method, method) == 0 &&
         strcmp(request->path, path) == 0;
}

static void serve_page(int client) {
  panel_respond(client, 200, "text/html; charset=utf-8", panel_page,
                panel_page_size());
}

static void serve_status(int client) {
  char json[STATUS_CAPACITY];
  if (panel_status_write(json, sizeof(json))) {
    panel_respond_json(client, 200, json);
  } else {
    panel_respond_json(client, 500, "{\"error\":\"Status is too large.\"}");
  }
}

static void serve_log(int client) {
  char *text = malloc(LOG_CAPACITY);
  if (!text) {
    panel_respond_json(client, 500, "{\"error\":\"Out of memory.\"}");
    return;
  }

  size_t length = journal_read_recent(text, LOG_CAPACITY);
  panel_respond(client, 200, "text/plain; charset=utf-8", text, length);
  free(text);
}

/* Answers a change request: saved, or the reason it was not. */
static void respond_saved(int client, const char *problem) {
  if (!problem) {
    panel_respond_json(client, 200, "{\"saved\":true}");
    return;
  }

  char body[256];
  json_writer json;
  json_writer_init(&json, body, sizeof(body));
  json_write(&json, "{\"error\":");
  json_write_string(&json, problem);
  json_write(&json, "}");
  panel_respond_json(client, 400, body);
}

static void save_settings(int client, const panel_request *request) {
  const char *problem = NULL;
  panel_settings_apply(request->body, request->body_length, &problem);
  respond_saved(client, problem);
}

static void save_card_choice(int client, const panel_request *request) {
  const char *problem = NULL;
  panel_card_choice_apply(request->body, request->body_length, &problem);
  respond_saved(client, problem);
}

/* Both answer at once; the page follows progress through /api/status. */
static void check_for_update(int client) {
  self_update_check_now();
  panel_respond_json(client, 202, "{\"checking\":true}");
}

static void install_update(int client) {
  self_update_install();
  panel_respond_json(client, 202, "{\"installing\":true}");
}

/*
 * A newer copy of the payload asks the running one to step aside. Only the
 * console itself may ask, so nobody on the network can stop the daemon.
 */
static void shut_down(int client) {
  panel_respond_json(client, 200, "{\"stopping\":true}");
  close(client);
  journal_info("stopping: a new copy of the payload is taking over");
  exit(0);
}

void panel_routes_handle(int client, const panel_request *request) {
  if (is(request, "GET", "/")) {
    serve_page(client);
  } else if (is(request, "GET", "/api/status")) {
    serve_status(client);
  } else if (is(request, "GET", "/api/log")) {
    serve_log(client);
  } else if (is(request, "POST", "/api/settings")) {
    save_settings(client, request);
  } else if (is(request, "POST", "/api/card")) {
    save_card_choice(client, request);
  } else if (is(request, "GET", "/api/games/search")) {
    panel_games_search(client, request->query);
  } else if (is(request, "GET", "/api/games/played")) {
    panel_games_played(client);
  } else if (is(request, "POST", "/api/update/check")) {
    check_for_update(client);
  } else if (is(request, "POST", "/api/update/install")) {
    install_update(client);
  } else if (is(request, "POST", "/api/shutdown") && request->is_from_console) {
    shut_down(client);
  } else {
    panel_respond_json(client, 404, "{\"error\":\"Not found.\"}");
  }
}
