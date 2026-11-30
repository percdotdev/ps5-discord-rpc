#include "game_metadata/game_name.h"

#include <stdbool.h>
#include <stdio.h>

#include "game_metadata/param_json.h"
#include "game_metadata/param_sfo.h"

/* Directories that may hold a title's metadata, most authoritative first. */
static const char *const metadata_directories[] = {
    "/mnt/sandbox/pfsmnt/%s-app0/sce_sys",
    "/user/appmeta/%s",
    "/system_data/priv/appmeta/%s",
};

static bool read_name_from(const char *directory_format, const char *title_id,
                           char *name, size_t capacity) {
  char directory[160];
  char path[192];
  snprintf(directory, sizeof(directory), directory_format, title_id);

  snprintf(path, sizeof(path), "%s/param.json", directory);
  if (param_json_read_title(path, name, capacity)) {
    return true;
  }

  snprintf(path, sizeof(path), "%s/param.sfo", directory);
  return param_sfo_read_title(path, name, capacity);
}

void game_name_resolve(const char *title_id, char *name, size_t capacity) {
  size_t count = sizeof(metadata_directories) / sizeof(metadata_directories[0]);

  for (size_t i = 0; i < count; i++) {
    if (read_name_from(metadata_directories[i], title_id, name, capacity)) {
      return;
    }
  }
  snprintf(name, capacity, "%s", title_id);
}
