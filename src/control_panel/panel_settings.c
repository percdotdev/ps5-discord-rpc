#include "control_panel/panel_settings.h"

#include <ctype.h>
#include <string.h>

#include "config/config.h"
#include "config/config_limits.h"
#include "journal/journal.h"
#include "json/json_reader.h"
#include "runtime_state/live_settings.h"

/* config.ini is line based, so values must stay on one line. */
static void flatten(char *text) {
  for (char *cursor = text; *cursor; cursor++) {
    if ((unsigned char)*cursor < 0x20) {
      *cursor = ' ';
    }
  }
}

/* Removes surrounding spaces and quotes, which often come along when a
 * token is copied out of a browser. */
static void clean_token(char *token) {
  size_t length = strlen(token);
  while (length > 0 &&
         (isspace((unsigned char)token[length - 1]) || token[length - 1] == '"')) {
    token[--length] = '\0';
  }

  size_t skipped = strspn(token, " \t\"");
  memmove(token, token + skipped, length - skipped + 1);
}

static void read_text(json_slice root, const char *key, char *field,
                      size_t capacity) {
  json_slice value;
  if (json_object_get(root, key, &value) &&
      json_read_string(value, field, capacity)) {
    flatten(field);
  }
}

static void read_flag(json_slice root, const char *key, bool *field) {
  json_slice value;
  if (json_object_get(root, key, &value)) {
    json_read_boolean(value, field);
  }
}

static bool is_all_digits(const char *text) {
  if (*text == '\0') {
    return false;
  }
  for (; *text; text++) {
    if (!isdigit((unsigned char)*text)) {
      return false;
    }
  }
  return true;
}

static const char *read_changes(json_slice root, config *settings) {
  char token[sizeof(settings->discord_token)] = "";
  json_slice value;
  long long poll_interval = settings->poll_interval_sec;

  read_text(root, "discord_token", token, sizeof(token));
  clean_token(token);
  if (token[0] != '\0') {
    strcpy(settings->discord_token, token);
  }

  read_text(root, "application_id", settings->application_id,
            sizeof(settings->application_id));
  if (settings->application_id[0] == '\0') {
    strcpy(settings->application_id, CONFIG_DEFAULT_APPLICATION_ID);
  }
  if (!is_all_digits(settings->application_id)) {
    return "The application ID must be a number.";
  }

  if (json_object_get(root, "poll_interval_sec", &value) &&
      !json_read_integer(value, &poll_interval)) {
    return "The check interval must be a number.";
  }
  if (poll_interval < CONFIG_MIN_POLL_INTERVAL_SEC ||
      poll_interval > CONFIG_MAX_POLL_INTERVAL_SEC) {
    return "The check interval must be between 1 and 3600 seconds.";
  }
  settings->poll_interval_sec = (int)poll_interval;

  read_flag(root, "show_elapsed_time", &settings->show_elapsed_time);
  read_flag(root, "show_cover_art", &settings->show_cover_art);
  read_flag(root, "cover_art_public_dns", &settings->cover_art_public_dns);
  read_text(root, "idle_status", settings->idle_status,
            sizeof(settings->idle_status));
  read_text(root, "details_text", settings->details_text,
            sizeof(settings->details_text));
  read_text(root, "state_text", settings->state_text,
            sizeof(settings->state_text));
  return NULL;
}

bool panel_settings_apply(const char *json, size_t length,
                          const char **problem) {
  json_slice root = json_slice_of(json, length);
  json_slice probe;
  config settings;

  /* An object with no recognisable field is not a settings form. */
  if (!json_object_get(root, "poll_interval_sec", &probe) &&
      !json_object_get(root, "discord_token", &probe)) {
    *problem = "The settings could not be read.";
    return false;
  }

  live_settings_read(&settings);
  *problem = read_changes(root, &settings);
  if (*problem) {
    return false;
  }

  if (live_settings_replace(&settings) != 0) {
    *problem = "The settings could not be saved to the console.";
    return false;
  }
  journal_info("control panel: settings saved");
  return true;
}
