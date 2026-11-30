#include "check.h"
#include "discord_gateway/gateway_event.h"
#include "discord_gateway/gateway_payload.h"
#include "discord_gateway/reconnect_backoff.h"

static websocket_message message_of(const char *head, const char *tail) {
  websocket_message message = {0};
  message.head_length = strlen(head);
  message.tail_length = strlen(tail);
  memcpy(message.head, head, message.head_length + 1);
  memcpy(message.tail, tail, message.tail_length + 1);
  return message;
}

static void test_events(void) {
  gateway_event event;
  websocket_message message;

  message = message_of(
      "{\"t\":null,\"s\":null,\"op\":10,\"d\":{\"heartbeat_interval\":41250,"
      "\"_trace\":[\"x\"]}}",
      "");
  CHECK(gateway_event_parse(&message, &event));
  CHECK(event.opcode == GATEWAY_OP_HELLO);
  CHECK(event.heartbeat_interval_ms == 41250);
  CHECK(!event.has_sequence);

  /* A READY whose body was cut off after the head buffer filled up. */
  message = message_of("{\"t\":\"READY\",\"s\":1,\"op\":0,\"d\":{\"v\":10,\"user", "");
  CHECK(gateway_event_parse(&message, &event));
  CHECK(event.opcode == GATEWAY_OP_DISPATCH);
  CHECK(event.has_sequence && event.sequence == 1);
  CHECK_TEXT(event.type, "READY");

  /* Envelope fields after a huge "d": only visible in the tail. */
  message = message_of("{\"d\":{\"guilds\":[{\"op\":99,\"id\":\"1",
                       "\"}]},\"op\":0,\"s\":57,\"t\":\"READY\"}");
  CHECK(gateway_event_parse(&message, &event));
  CHECK(event.opcode == 0);
  CHECK(event.has_sequence && event.sequence == 57);

  message = message_of("{\"t\":null,\"s\":null,\"op\":11}", "");
  CHECK(gateway_event_parse(&message, &event));
  CHECK(event.opcode == GATEWAY_OP_HEARTBEAT_ACK);

  message = message_of("not json", "not json");
  CHECK(!gateway_event_parse(&message, &event));
}

static void test_payloads(void) {
  char payload[GATEWAY_PAYLOAD_CAPACITY];
  presence playing = {.has_activity = true,
                      .activity_name = "Ratchet \"&\" Clank",
                      .has_start_time = true,
                      .started_at_ms = 1700000000000LL};
  presence cleared = {0};

  gateway_payload_heartbeat(payload, sizeof(payload), true, 42);
  CHECK_TEXT(payload, "{\"op\":1,\"d\":42}");
  gateway_payload_heartbeat(payload, sizeof(payload), false, 0);
  CHECK_TEXT(payload, "{\"op\":1,\"d\":null}");

  gateway_payload_presence(payload, sizeof(payload), &playing);
  CHECK_TEXT(payload,
             "{\"op\":3,\"d\":{\"since\":null,\"activities\":[{\"name\":"
             "\"Ratchet \\\"&\\\" Clank\",\"type\":0,\"timestamps\":"
             "{\"start\":1700000000000}}],\"status\":\"online\","
             "\"afk\":false}}");

  playing.has_start_time = false;
  gateway_payload_presence(payload, sizeof(payload), &playing);
  CHECK(strstr(payload, "timestamps") == NULL);

  gateway_payload_presence(payload, sizeof(payload), &cleared);
  CHECK(strstr(payload, "\"activities\":[]") != NULL);

  gateway_payload_identify(payload, sizeof(payload), "tok\"en", &cleared);
  CHECK(strstr(payload, "\"op\":2") != NULL);
  CHECK(strstr(payload, "\"token\":\"tok\\\"en\"") != NULL);
  CHECK(strstr(payload, "\"os\":\"PlayStation 5\"") != NULL);
  CHECK(strstr(payload, "\"browser\":\"ps5-discord-rpc\"") != NULL);
  CHECK(strstr(payload, "\"device\":\"ps5\"") != NULL);
}

static void test_rich_payload(void) {
  char payload[GATEWAY_PAYLOAD_CAPACITY];
  char tiny[64];
  presence rich = {.has_activity = true,
                   .activity_name = "Astro Bot",
                   .application_id = "42",
                   .details = "Playing on PlayStation 5",
                   .state = "x", /* too short for Discord: left out */
                   .large_image = "mp:external/cover",
                   .large_text = "Astro Bot",
                   .small_image = "mp:external/badge",
                   .small_text = "PlayStation 5"};

  CHECK(gateway_payload_presence(payload, sizeof(payload), &rich));
  CHECK_TEXT(payload,
             "{\"op\":3,\"d\":{\"since\":null,\"activities\":[{\"name\":"
             "\"Astro Bot\",\"type\":0,\"application_id\":\"42\","
             "\"details\":\"Playing on PlayStation 5\",\"assets\":{"
             "\"large_image\":\"mp:external/cover\",\"large_text\":"
             "\"Astro Bot\",\"small_image\":\"mp:external/badge\","
             "\"small_text\":\"PlayStation 5\"}}],\"status\":\"online\","
             "\"afk\":false}}");

  /* Without a large image there is no assets object at all. */
  rich.large_image[0] = '\0';
  CHECK(gateway_payload_presence(payload, sizeof(payload), &rich));
  CHECK(strstr(payload, "assets") == NULL);

  CHECK(!gateway_payload_presence(tiny, sizeof(tiny), &rich));
}

static void test_backoff(void) {
  reconnect_backoff backoff = {0};
  int expected[] = {2, 4, 8, 16, 32, 60, 60, 60};

  for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++) {
    CHECK(reconnect_backoff_next_delay_sec(&backoff) == expected[i]);
  }
  reconnect_backoff_reset(&backoff);
  CHECK(reconnect_backoff_next_delay_sec(&backoff) == 2);
}

void test_discord_gateway(void) {
  test_events();
  test_payloads();
  test_rich_payload();
  test_backoff();
}
