#include "self_update/manager_answer.h"

#include <stdio.h>
#include <string.h>

#include "json/json_reader.h"

static bool flag(json_slice object, const char *key) {
  json_slice value;
  bool is_set = false;

  return json_object_get(object, key, &value) &&
         json_read_boolean(value, &is_set) && is_set;
}

static void text(json_slice object, const char *key, char *out,
                 size_t capacity) {
  json_slice value;

  if (!json_object_get(object, key, &value) ||
      !json_read_string(value, out, capacity)) {
    out[0] = '\0';
  }
}

void manager_answer_error(const char *json, size_t length, char *code,
                          size_t capacity) {
  json_slice answer = json_slice_of(json, length);
  json_slice ok;
  bool succeeded = false;

  if (!json_object_get(answer, "ok", &ok) ||
      !json_read_boolean(ok, &succeeded)) {
    snprintf(code, capacity, "unreadable");
    return;
  }
  if (succeeded) {
    code[0] = '\0';
    return;
  }

  text(answer, "error", code, capacity);
  if (code[0] == '\0') {
    snprintf(code, capacity, "unreadable");
  }
}

bool manager_answer_info(const char *json, size_t length, bool *is_enabled) {
  json_slice answer = json_slice_of(json, length);
  json_slice enabled;

  return flag(answer, "ok") && json_object_get(answer, "enabled", &enabled) &&
         json_read_boolean(enabled, is_enabled);
}

bool manager_answer_status(const char *json, size_t length,
                           manager_status *status) {
  json_slice answer = json_slice_of(json, length);
  json_slice slots;
  json_slice copy;

  memset(status, 0, sizeof(*status));
  if (!flag(answer, "ok")) {
    return false;
  }

  /* Several installed copies are rare; the first one listed is managed. */
  status->installed = flag(answer, "installed") &&
                      json_object_get(answer, "slots", &slots) &&
                      json_array_first(slots, &copy);
  if (!status->installed) {
    return true;
  }

  text(copy, "slot", status->slot, sizeof(status->slot));
  text(copy, "installed_version", status->installed_version,
       sizeof(status->installed_version));
  text(copy, "latest_version", status->latest_version,
       sizeof(status->latest_version));
  status->stale = flag(copy, "stale");
  status->update_available =
      flag(copy, "update_available") && flag(copy, "updatable");
  return true;
}

bool manager_answer_update(const char *json, size_t length, bool *was_updated,
                           char *slot, size_t slot_capacity) {
  json_slice answer = json_slice_of(json, length);
  char new_slot[MANAGER_SLOT_SIZE];

  if (!flag(answer, "ok")) {
    return false;
  }

  *was_updated = flag(answer, "updated");
  text(answer, "slot", new_slot, sizeof(new_slot));
  if (new_slot[0] != '\0') {
    snprintf(slot, slot_capacity, "%s", new_slot);
  }
  return true;
}
