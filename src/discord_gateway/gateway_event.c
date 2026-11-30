#include "discord_gateway/gateway_event.h"

#include <stdlib.h>
#include <string.h>

#include "json/json_reader.h"

/*
 * Discord writes "t", "s" and "op" before "d", so they are normally found
 * in the head of the message. If a payload ever puts a huge "d" first,
 * the envelope fields end up at the very end instead; this recovers them
 * from the tail.
 */
static bool read_number_from_tail(const websocket_message *message,
                                  const char *field, long long *number) {
  const char *last = NULL;
  for (const char *match = strstr(message->tail, field); match;
       match = strstr(match + 1, field)) {
    last = match;
  }
  if (!last) {
    return false;
  }

  const char *digits = last + strlen(field);
  char *parsed_end;
  *number = strtoll(digits, &parsed_end, 10);
  return parsed_end != digits;
}

static bool read_number(const websocket_message *message, json_slice root,
                        const char *key, const char *tail_field,
                        long long *number) {
  json_slice value;
  if (json_object_get(root, key, &value)) {
    return json_read_integer(value, number);
  }
  return read_number_from_tail(message, tail_field, number);
}

static void read_hello(json_slice root, gateway_event *event) {
  json_slice data;
  json_slice interval;
  if (json_object_get(root, "d", &data) &&
      json_object_get(data, "heartbeat_interval", &interval)) {
    json_read_integer(interval, &event->heartbeat_interval_ms);
  }
}

bool gateway_event_parse(const websocket_message *message,
                         gateway_event *event) {
  json_slice root = json_slice_of(message->head, message->head_length);
  json_slice type;
  long long opcode;

  memset(event, 0, sizeof(*event));
  if (!read_number(message, root, "op", "\"op\":", &opcode)) {
    return false;
  }

  event->opcode = (int)opcode;
  event->has_sequence =
      read_number(message, root, "s", "\"s\":", &event->sequence);
  if (json_object_get(root, "t", &type)) {
    json_read_string(type, event->type, sizeof(event->type));
  }
  if (event->opcode == GATEWAY_OP_HELLO) {
    read_hello(root, event);
  }
  return true;
}
