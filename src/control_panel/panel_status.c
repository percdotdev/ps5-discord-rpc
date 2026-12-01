#include "control_panel/panel_status.h"

#include <string.h>

#include "clock/clock.h"
#include "config/config.h"
#include "runtime_state/version.h"
#include "json/json_writer.h"
#include "runtime_state/live_settings.h"
#include "runtime_state/status_board.h"
#include "self_update/update_board.h"
#include "shown_game/hidden_titles.h"

#define TOKEN_HINT_LENGTH 4

static void write_text(json_writer *json, const char *key, const char *value) {
  json_write(json, ",\"");
  json_write(json, key);
  json_write(json, "\":");
  json_write_string(json, value);
}

static void write_flag(json_writer *json, const char *key, bool value) {
  json_write(json, ",\"");
  json_write(json, key);
  json_write(json, "\":");
  json_write_boolean(json, value);
}

static void write_number(json_writer *json, const char *key, long long value) {
  json_write(json, ",\"");
  json_write(json, key);
  json_write(json, "\":");
  json_write_integer(json, value);
}

static void write_card(json_writer *json, const status_snapshot *status) {
  const presence *shown = &status->shown;

  json_write(json, ",\"card\":{\"visible\":");
  json_write_boolean(json, shown->has_activity);
  write_text(json, "name", shown->activity_name);
  write_text(json, "details", shown->details);
  write_text(json, "state", shown->state);
  write_text(json, "cover_url", status->cover_url);
  write_flag(json, "has_timer", shown->has_start_time);
  write_number(json, "started_at_ms", shown->started_at_ms);
  json_write(json, "}");
}

static void write_settings(json_writer *json, const config *settings) {
  bool has_token = config_has_token(settings);
  size_t token_length = strlen(settings->discord_token);
  const char *hint = has_token && token_length > TOKEN_HINT_LENGTH
                         ? settings->discord_token + token_length -
                               TOKEN_HINT_LENGTH
                         : "";

  json_write(json, ",\"settings\":{\"has_token\":");
  json_write_boolean(json, has_token);
  write_text(json, "token_hint", hint);
  write_text(json, "application_id", settings->application_id);
  write_number(json, "poll_interval_sec", settings->poll_interval_sec);
  write_flag(json, "show_elapsed_time", settings->show_elapsed_time);
  write_flag(json, "show_cover_art", settings->show_cover_art);
  write_flag(json, "cover_art_public_dns", settings->cover_art_public_dns);
  write_text(json, "idle_status", settings->idle_status);
  write_text(json, "details_text", settings->details_text);
  write_text(json, "state_text", settings->state_text);
  json_write(json, "}");
}

/* What the owner chose to show in place of the plain running game. */
static void write_choice(json_writer *json, const status_snapshot *status,
                         const config *settings) {
  json_write(json, ",\"choice\":{\"paused\":");
  json_write_boolean(json, settings->sharing_paused);
  write_text(json, "picked_name", settings->picked_game_name);
  write_text(json, "picked_title_id", settings->picked_game_title_id);
  write_flag(json, "running_is_hidden",
             status->is_playing &&
                 hidden_titles_contain(settings->hidden_titles,
                                       status->title_id));
  json_write(json, "}");
}

static void write_update(json_writer *json) {
  update_snapshot update;
  update_board_read(&update);

  json_write(json, ",\"update\":{\"state\":");
  json_write_string(json, update_state_name(update.state));
  write_text(json, "installed_version", update.installed_version);
  write_text(json, "latest_version", update.latest_version);
  write_text(json, "problem", update.problem);
  json_write(json, "}");
}

bool panel_status_write(char *text, size_t capacity) {
  status_snapshot status;
  config settings;
  json_writer json;

  status_board_read(&status);
  live_settings_read(&settings);
  json_writer_init(&json, text, capacity);

  json_write(&json, "{\"version\":\"" DAEMON_VERSION "\"");
  write_text(&json, "link", link_state_name(status.link));
  write_flag(&json, "is_playing", status.is_playing);
  write_text(&json, "title_id", status.title_id);
  write_text(&json, "game_name", status.game_name);
  write_text(&json, "psversion", status.firmware);
  write_number(&json, "now_ms", clock_unix_ms());
  write_number(&json, "running_since_ms", status.started_at_ms);
  write_card(&json, &status);
  write_settings(&json, &settings);
  write_choice(&json, &status, &settings);
  write_update(&json);
  json_write(&json, "}");

  return !json.overflowed;
}
