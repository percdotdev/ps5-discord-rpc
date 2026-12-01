#include "control_panel/panel_card_choice.h"

#include <string.h>

#include "config/config.h"
#include "game_detection/title_id.h"
#include "journal/journal.h"
#include "json/json_reader.h"
#include "runtime_state/live_settings.h"
#include "shown_game/hidden_titles.h"

static bool read_text(json_slice root, const char *key, char *text,
                      size_t capacity) {
  json_slice value;
  text[0] = '\0';
  return json_object_get(root, key, &value) &&
         json_read_string(value, text, capacity);
}

/* config.ini is line based, so values must stay on one line. */
static void flatten(char *text) {
  for (char *cursor = text; *cursor; cursor++) {
    if ((unsigned char)*cursor < 0x20) {
      *cursor = ' ';
    }
  }
}

static const char *pick_game(json_slice root, config *settings) {
  char name[sizeof(settings->picked_game_name)];
  char title_id[sizeof(settings->picked_game_title_id)];

  read_text(root, "picked_name", name, sizeof(name));
  read_text(root, "picked_title_id", title_id, sizeof(title_id));
  flatten(name);
  if (title_id[0] != '\0' && !title_id_is_game(title_id)) {
    return "That is not a game's title ID.";
  }

  strcpy(settings->picked_game_name, name);
  strcpy(settings->picked_game_title_id, name[0] != '\0' ? title_id : "");
  return NULL;
}

static const char *hide_game(json_slice root, config *settings) {
  char title_id[TITLE_ID_SIZE];
  json_slice value;
  bool is_hidden = true;

  read_text(root, "hidden_title_id", title_id, sizeof(title_id));
  if (json_object_get(root, "hidden", &value)) {
    json_read_boolean(value, &is_hidden);
  }
  if (!title_id_is_game(title_id)) {
    return "That is not a game's title ID.";
  }
  if (!hidden_titles_set(settings->hidden_titles,
                         sizeof(settings->hidden_titles), title_id,
                         is_hidden)) {
    return "The list of hidden games is full. Unhide one first.";
  }
  return NULL;
}

static const char *read_choice(json_slice root, config *settings) {
  json_slice value;

  if (json_object_get(root, "paused", &value)) {
    return json_read_boolean(value, &settings->sharing_paused)
               ? NULL
               : "The request could not be read.";
  }
  if (json_object_get(root, "picked_name", &value)) {
    return pick_game(root, settings);
  }
  if (json_object_get(root, "hidden_title_id", &value)) {
    return hide_game(root, settings);
  }
  return "The request could not be read.";
}

bool panel_card_choice_apply(const char *json, size_t length,
                             const char **problem) {
  config settings;
  live_settings_read(&settings);

  *problem = read_choice(json_slice_of(json, length), &settings);
  if (*problem) {
    return false;
  }
  if (live_settings_replace(&settings) != 0) {
    *problem = "The change could not be saved to the console.";
    return false;
  }
  journal_info("control panel: card choice saved");
  return true;
}
