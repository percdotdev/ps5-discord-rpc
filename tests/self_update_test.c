#include "check.h"
#include "self_update/manager_answer.h"
#include "self_update/manager_query.h"

#define PARSE(function, json, ...) function(json, strlen(json), __VA_ARGS__)

static void test_errors(void) {
  char code[MANAGER_ERROR_SIZE];

  PARSE(manager_answer_error, "{\"ok\":true,\"updated\":false}", code,
        sizeof(code));
  CHECK_TEXT(code, "");
  PARSE(manager_answer_error,
        "{ \"ok\": false, \"error\": \"busy\", \"message\": \"Try later\" }",
        code, sizeof(code));
  CHECK_TEXT(code, "busy");
  PARSE(manager_answer_error, "{\"ok\":false}", code, sizeof(code));
  CHECK_TEXT(code, "unreadable");
  PARSE(manager_answer_error, "<html>404</html>", code, sizeof(code));
  CHECK_TEXT(code, "unreadable");
}

static void test_info(void) {
  bool is_enabled = false;

  CHECK(PARSE(manager_answer_info,
              "{\"ok\":true,\"version\":\"0.6.5\",\"api\":1,\"enabled\":true}",
              &is_enabled));
  CHECK(is_enabled);
  CHECK(PARSE(manager_answer_info, "{\"ok\":true,\"api\":1,\"enabled\":false}",
              &is_enabled));
  CHECK(!is_enabled);
  CHECK(!PARSE(manager_answer_info, "{\"ok\":false,\"error\":\"not_found\"}",
               &is_enabled));
  CHECK(!PARSE(manager_answer_info, "", &is_enabled));
}

static void test_status(void) {
  manager_status status;

  CHECK(PARSE(manager_answer_status,
              "{\"ok\":true,\"id\":\"ps5-discord-rpc\",\"installed\":true,"
              "\"slots\":[{\"slot\":\"repo/ps5-discord-rpc@1a2b3c4d\","
              "\"kind\":\"repo\",\"installed_version\":\"v0.3.0\","
              "\"latest_version\":\"v0.3.1\",\"update_available\":true,"
              "\"updatable\":true,\"some_new_field\":[1,2],\"stale\":false}]}",
              &status));
  CHECK(status.installed);
  CHECK(status.update_available);
  CHECK(!status.stale);
  CHECK_TEXT(status.slot, "repo/ps5-discord-rpc@1a2b3c4d");
  CHECK_TEXT(status.installed_version, "v0.3.0");
  CHECK_TEXT(status.latest_version, "v0.3.1");

  /* An uploaded copy can be newer in the catalogue but cannot be updated. */
  CHECK(PARSE(manager_answer_status,
              "{\"ok\":true,\"installed\":true,\"slots\":[{\"slot\":"
              "\"local/x\",\"kind\":\"local\",\"installed_version\":\"\","
              "\"update_available\":true,\"updatable\":false,"
              "\"reason\":\"local_slot\",\"stale\":true}]}",
              &status));
  CHECK(status.installed);
  CHECK(!status.update_available);
  CHECK(status.stale);
  CHECK_TEXT(status.latest_version, "");

  CHECK(PARSE(manager_answer_status,
              "{\"ok\":true,\"id\":\"x\",\"installed\":false,\"slots\":[]}",
              &status));
  CHECK(!status.installed);
  CHECK_TEXT(status.slot, "");

  CHECK(!PARSE(manager_answer_status,
               "{\"ok\":false,\"error\":\"api_disabled\"}", &status));
}

static void test_update(void) {
  char slot[MANAGER_SLOT_SIZE] = "repo/old@1";
  bool was_updated = false;

  CHECK(PARSE(manager_answer_update,
              "{\"ok\":true,\"updated\":true,\"slot\":\"repo/new@2\","
              "\"previous_version\":\"v0.3.0\",\"version\":\"v0.3.1\"}",
              &was_updated, slot, sizeof(slot)));
  CHECK(was_updated);
  CHECK_TEXT(slot, "repo/new@2");

  CHECK(PARSE(manager_answer_update, "{\"ok\":true,\"updated\":false}",
              &was_updated, slot, sizeof(slot)));
  CHECK(!was_updated);
  CHECK_TEXT(slot, "repo/new@2"); /* kept when the answer names none */

  CHECK(!PARSE(manager_answer_update, "{\"ok\":false,\"error\":\"busy\"}",
               &was_updated, slot, sizeof(slot)));
}

static void test_query(void) {
  char query[64];

  CHECK(manager_query_for_slot(query, sizeof(query), "update",
                               "repo/ps5-discord-rpc@1a2b3c4d"));
  CHECK_TEXT(query, "update?slot=repo%2Fps5-discord-rpc%401a2b3c4d");
  CHECK(manager_query_for_slot(query, sizeof(query), "launch", "a b&c"));
  CHECK_TEXT(query, "launch?slot=a%20b%26c");

  CHECK(!manager_query_for_slot(query, 16, "update", "repo/too-long"));
  CHECK(!manager_query_for_slot(query, 8, "update", ""));
}

void test_self_update(void) {
  test_errors();
  test_info();
  test_status();
  test_update();
  test_query();
}
