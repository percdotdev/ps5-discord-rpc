#include "game_detection/sandbox_mount.h"

#include <dirent.h>
#include <string.h>

#define APP_MOUNT_SUFFIX "-app0"

static bool is_app_mount(const char *name) {
  return strlen(name) == TITLE_ID_LENGTH + strlen(APP_MOUNT_SUFFIX) &&
         strcmp(name + TITLE_ID_LENGTH, APP_MOUNT_SUFFIX) == 0;
}

bool sandbox_mount_title_id(char title_id[TITLE_ID_SIZE]) {
  DIR *directory = opendir(SANDBOX_MOUNT_ROOT);
  if (!directory) {
    return false;
  }

  bool found = false;
  struct dirent *entry;
  while (!found && (entry = readdir(directory))) {
    found = is_app_mount(entry->d_name) &&
            title_id_copy_game(entry->d_name, title_id);
  }

  closedir(directory);
  return found;
}
