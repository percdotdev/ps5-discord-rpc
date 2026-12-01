#include "config/config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "config/config_limits.h"
#include "storage/data_directory.h"

#define COPY_TEXT(field, value) snprintf(field, sizeof(field), "%s", value)

static char *trim(char *text) {
  while (isspace((unsigned char)*text)) {
    text++;
  }
  char *end = text + strlen(text);
  while (end > text && isspace((unsigned char)end[-1])) {
    *--end = '\0';
  }
  return text;
}

static int clamp(int value, int minimum, int maximum, int fallback) {
  return value >= minimum && value <= maximum ? value : fallback;
}

void config_set_defaults(config *settings) {
  memset(settings, 0, sizeof(*settings));
  COPY_TEXT(settings->application_id, CONFIG_DEFAULT_APPLICATION_ID);
  COPY_TEXT(settings->idle_status, CONFIG_DEFAULT_IDLE_STATUS);
  COPY_TEXT(settings->details_text, CONFIG_DEFAULT_DETAILS_TEXT);
  COPY_TEXT(settings->state_text, CONFIG_DEFAULT_STATE_TEXT);
  settings->poll_interval_sec = CONFIG_DEFAULT_POLL_INTERVAL_SEC;
  settings->show_elapsed_time = true;
  settings->show_cover_art = true;
  settings->cover_art_public_dns = true;
  settings->web_port = CONFIG_DEFAULT_WEB_PORT;
}

static void apply_setting(config *settings, const char *key,
                          const char *value) {
  if (strcmp(key, "discord_token") == 0) {
    COPY_TEXT(settings->discord_token, value);
  } else if (strcmp(key, "discord_application_id") == 0) {
    COPY_TEXT(settings->application_id, value);
  } else if (strcmp(key, "poll_interval_sec") == 0) {
    settings->poll_interval_sec =
        clamp(atoi(value), CONFIG_MIN_POLL_INTERVAL_SEC,
              CONFIG_MAX_POLL_INTERVAL_SEC, CONFIG_DEFAULT_POLL_INTERVAL_SEC);
  } else if (strcmp(key, "show_elapsed_time") == 0) {
    settings->show_elapsed_time = atoi(value) != 0;
  } else if (strcmp(key, "show_cover_art") == 0) {
    settings->show_cover_art = atoi(value) != 0;
  } else if (strcmp(key, "cover_art_public_dns") == 0) {
    settings->cover_art_public_dns = atoi(value) != 0;
  } else if (strcmp(key, "idle_status") == 0) {
    COPY_TEXT(settings->idle_status, value);
  } else if (strcmp(key, "details_text") == 0) {
    COPY_TEXT(settings->details_text, value);
  } else if (strcmp(key, "state_text") == 0) {
    COPY_TEXT(settings->state_text, value);
  } else if (strcmp(key, "web_port") == 0) {
    settings->web_port = clamp(atoi(value), CONFIG_MIN_WEB_PORT,
                               CONFIG_MAX_WEB_PORT, CONFIG_DEFAULT_WEB_PORT);
  } else if (strcmp(key, "sharing_paused") == 0) {
    settings->sharing_paused = atoi(value) != 0;
  } else if (strcmp(key, "picked_game_name") == 0) {
    COPY_TEXT(settings->picked_game_name, value);
  } else if (strcmp(key, "picked_game_title_id") == 0) {
    COPY_TEXT(settings->picked_game_title_id, value);
  } else if (strcmp(key, "hidden_titles") == 0) {
    COPY_TEXT(settings->hidden_titles, value);
  }
}

static void parse_line(config *settings, char *line) {
  char *text = trim(line);
  if (*text == '\0' || *text == '#' || *text == ';') {
    return;
  }

  char *separator = strchr(text, '=');
  if (!separator) {
    return;
  }

  *separator = '\0';
  apply_setting(settings, trim(text), trim(separator + 1));
}

config_status config_load(config *settings) {
  config_set_defaults(settings);

  if (access(CONFIG_PATH, F_OK) != 0) {
    COPY_TEXT(settings->discord_token, CONFIG_TOKEN_PLACEHOLDER);
    return config_save(settings) == 0 ? CONFIG_CREATED : CONFIG_UNREADABLE;
  }

  FILE *file = fopen(CONFIG_PATH, "r");
  if (!file) {
    return CONFIG_UNREADABLE;
  }

  char line[512];
  while (fgets(line, sizeof(line), file)) {
    parse_line(settings, line);
  }
  fclose(file);
  return CONFIG_LOADED;
}

int config_save(const config *settings) {
  if (data_directory_ensure() != 0) {
    return -1;
  }

  FILE *file = fopen(CONFIG_PATH, "w");
  if (!file) {
    return -1;
  }

  fprintf(file,
          "discord_token=%s\n"
          "discord_application_id=%s\n"
          "poll_interval_sec=%d\n"
          "show_elapsed_time=%d\n"
          "show_cover_art=%d\n"
          "cover_art_public_dns=%d\n"
          "idle_status=%s\n"
          "details_text=%s\n"
          "state_text=%s\n"
          "web_port=%d\n"
          "sharing_paused=%d\n"
          "picked_game_name=%s\n"
          "picked_game_title_id=%s\n"
          "hidden_titles=%s\n",
          settings->discord_token, settings->application_id,
          settings->poll_interval_sec, settings->show_elapsed_time,
          settings->show_cover_art, settings->cover_art_public_dns,
          settings->idle_status, settings->details_text, settings->state_text,
          settings->web_port, settings->sharing_paused,
          settings->picked_game_name, settings->picked_game_title_id,
          settings->hidden_titles);

  return fclose(file) == 0 ? 0 : -1;
}

bool config_has_token(const config *settings) {
  return settings->discord_token[0] != '\0' &&
         strcmp(settings->discord_token, CONFIG_TOKEN_PLACEHOLDER) != 0;
}
