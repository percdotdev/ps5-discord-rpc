#include "game_metadata/param_json.h"

#include <stdlib.h>
#include <string.h>

#include "json/json_reader.h"
#include "storage/file_contents.h"

#define MAX_PARAM_JSON_BYTES (512 * 1024)
#define UTF8_BOM "\xEF\xBB\xBF"
#define UTF8_BOM_SIZE 3
#define PREFERRED_LANGUAGE "en-US"

static bool read_title_name(json_slice object, char *title, size_t capacity) {
  json_slice name;
  return json_object_get(object, "titleName", &name) &&
         json_read_string(name, title, capacity) && title[0] != '\0';
}

static bool read_localized_title(json_slice localized, const char *language,
                                 char *title, size_t capacity) {
  json_slice parameters;
  return json_object_get(localized, language, &parameters) &&
         read_title_name(parameters, title, capacity);
}

static bool read_default_language_title(json_slice localized, char *title,
                                        size_t capacity) {
  json_slice language_value;
  char language[16];
  return json_object_get(localized, "defaultLanguage", &language_value) &&
         json_read_string(language_value, language, sizeof(language)) &&
         read_localized_title(localized, language, title, capacity);
}

static bool read_title(json_slice root, char *title, size_t capacity) {
  json_slice localized;
  if (json_object_get(root, "localizedParameters", &localized) &&
      (read_localized_title(localized, PREFERRED_LANGUAGE, title, capacity) ||
       read_default_language_title(localized, title, capacity))) {
    return true;
  }
  return read_title_name(root, title, capacity);
}

bool param_json_read_title(const char *path, char *title, size_t capacity) {
  size_t size;
  char *contents = file_contents_read(path, MAX_PARAM_JSON_BYTES, &size);
  if (!contents) {
    return false;
  }

  const char *text = contents;
  if (size >= UTF8_BOM_SIZE && memcmp(text, UTF8_BOM, UTF8_BOM_SIZE) == 0) {
    text += UTF8_BOM_SIZE;
    size -= UTF8_BOM_SIZE;
  }

  bool found = read_title(json_slice_of(text, size), title, capacity);
  free(contents);
  return found;
}
