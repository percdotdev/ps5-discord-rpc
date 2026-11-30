#include "discord_gateway/gateway_payload.h"

#include <string.h>

#include "json/json_writer.h"

#define ACTIVITY_TYPE_PLAYING 0
#define MIN_LINE_LENGTH 2 /* Discord rejects shorter details/state lines */

/* Writes ,"key":"value" unless the value is empty. */
static void write_optional(json_writer *json, const char *key,
                           const char *value) {
  if (value[0] == '\0') {
    return;
  }
  json_write(json, ",\"");
  json_write(json, key);
  json_write(json, "\":");
  json_write_string(json, value);
}

static void write_line(json_writer *json, const char *key, const char *line) {
  if (strlen(line) >= MIN_LINE_LENGTH) {
    write_optional(json, key, line);
  }
}

static void write_assets(json_writer *json, const presence *shown) {
  if (shown->large_image[0] == '\0') {
    return;
  }

  json_write(json, ",\"assets\":{\"large_image\":");
  json_write_string(json, shown->large_image);
  write_optional(json, "large_text", shown->large_text);
  if (shown->small_image[0] != '\0') {
    write_optional(json, "small_image", shown->small_image);
    write_optional(json, "small_text", shown->small_text);
  }
  json_write(json, "}");
}

static void write_activity(json_writer *json, const presence *shown) {
  json_write(json, "{\"name\":");
  json_write_string(json, shown->activity_name);
  json_write(json, ",\"type\":");
  json_write_integer(json, ACTIVITY_TYPE_PLAYING);

  write_optional(json, "application_id", shown->application_id);
  write_line(json, "details", shown->details);
  write_line(json, "state", shown->state);

  if (shown->has_start_time) {
    json_write(json, ",\"timestamps\":{\"start\":");
    json_write_integer(json, shown->started_at_ms);
    json_write(json, "}");
  }

  write_assets(json, shown);
  json_write(json, "}");
}

static void write_presence_body(json_writer *json, const presence *shown) {
  json_write(json, "{\"since\":null,\"activities\":[");
  if (shown->has_activity) {
    write_activity(json, shown);
  }
  json_write(json, "],\"status\":\"online\",\"afk\":false}");
}

bool gateway_payload_heartbeat(char *payload, size_t capacity,
                               bool has_sequence, long long sequence) {
  json_writer json;
  json_writer_init(&json, payload, capacity);

  json_write(&json, "{\"op\":1,\"d\":");
  if (has_sequence) {
    json_write_integer(&json, sequence);
  } else {
    json_write(&json, "null");
  }
  json_write(&json, "}");
  return !json.overflowed;
}

bool gateway_payload_identify(char *payload, size_t capacity,
                              const char *token, const presence *shown) {
  json_writer json;
  json_writer_init(&json, payload, capacity);

  json_write(&json, "{\"op\":2,\"d\":{\"token\":");
  json_write_string(&json, token);
  json_write(&json,
             ",\"intents\":0,\"properties\":{\"os\":\"PlayStation 5\","
             "\"browser\":\"ps5-discord-rpc\",\"device\":\"ps5\"},"
             "\"presence\":");
  write_presence_body(&json, shown);
  json_write(&json, "}}");
  return !json.overflowed;
}

bool gateway_payload_presence(char *payload, size_t capacity,
                              const presence *shown) {
  json_writer json;
  json_writer_init(&json, payload, capacity);

  json_write(&json, "{\"op\":3,\"d\":");
  write_presence_body(&json, shown);
  json_write(&json, "}");
  return !json.overflowed;
}
