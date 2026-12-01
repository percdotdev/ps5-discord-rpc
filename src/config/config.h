#pragma once

#include <stdbool.h>

#include "storage/data_directory.h"

#define CONFIG_PATH DATA_DIRECTORY "/config.ini"

typedef struct {
  char discord_token[256];
  char application_id[24]; /* Discord application the activity belongs to */
  int poll_interval_sec;
  bool show_elapsed_time;
  bool show_cover_art;
  bool cover_art_public_dns; /* look up covers even if console DNS blocks Sony */
  char idle_status[128];  /* empty means "clear presence when idle" */
  char details_text[128]; /* first line under the game name */
  char state_text[128];   /* second line under the game name */
  int web_port;           /* control panel port */
  bool sharing_paused;    /* show nothing on the profile for now */
  char picked_game_name[128];    /* shown instead of the running game */
  char picked_game_title_id[16]; /* its title ID, if it is a store game */
  char hidden_titles[256];       /* title IDs never shown, comma-separated */
} config;

typedef enum {
  CONFIG_LOADED,
  CONFIG_CREATED, /* no config existed; a default one was written */
  CONFIG_UNREADABLE,
} config_status;

void config_set_defaults(config *settings);

/* Loads config.ini, creating it with defaults if it does not exist. */
config_status config_load(config *settings);

/* Writes config.ini. Returns 0 on success. */
int config_save(const config *settings);

/* False while the token is empty or still the placeholder. */
bool config_has_token(const config *settings);
