#include "check.h"
#include "json/json_reader.h"
#include "json/json_writer.h"

static json_slice slice(const char *text) {
  return json_slice_of(text, strlen(text));
}

static void test_object_lookup(void) {
  json_slice root = slice(
      "{ \"a\": 1, \"nested\": {\"x\": [1, {\"a\": 9}], \"a\": 2}, \"s\": "
      "\"}\\\"{\", \"last\": -42 }");
  json_slice value;
  long long number = 0;
  char text[16];

  CHECK(json_object_get(root, "a", &value));
  CHECK(json_read_integer(value, &number) && number == 1);

  CHECK(json_object_get(root, "last", &value));
  CHECK(json_read_integer(value, &number) && number == -42);

  CHECK(json_object_get(root, "s", &value));
  CHECK(json_read_string(value, text, sizeof(text)));
  CHECK_TEXT(text, "}\"{");

  CHECK(json_object_get(root, "nested", &value));
  CHECK(json_object_get(value, "a", &value));
  CHECK(json_read_integer(value, &number) && number == 2);

  CHECK(!json_object_get(root, "x", &value));
  CHECK(!json_object_get(slice("{}"), "a", &value));
  CHECK(!json_object_get(slice("[1]"), "a", &value));
}

static void test_null_is_not_a_number(void) {
  json_slice value;
  long long number;
  CHECK(json_object_get(slice("{\"s\":null}"), "s", &value));
  CHECK(!json_read_integer(value, &number));
}

static void test_truncated_document(void) {
  json_slice root = slice("{\"t\":\"READY\",\"s\":1,\"op\":0,\"d\":{\"v\":10,\"us");
  json_slice value;
  long long number = -1;

  CHECK(json_object_get(root, "op", &value));
  CHECK(json_read_integer(value, &number) && number == 0);
  CHECK(!json_object_get(root, "d", &value));
  CHECK(!json_object_get(root, "missing", &value));
}

static void test_unescape(void) {
  json_slice value;
  char text[64];
  char tiny[5];

  CHECK(json_object_get(
      slice("{\"n\":\"A\\u00e9\\u2122 \\ud83c\\udfae\\n\\/\"}"), "n", &value));
  CHECK(json_read_string(value, text, sizeof(text)));
  CHECK_TEXT(text, "A\xC3\xA9\xE2\x84\xA2 \xF0\x9F\x8E\xAE\n/");

  /* Truncation never splits a multi-byte character. */
  CHECK(json_object_get(slice("{\"n\":\"abc\xE2\x84\xA2\"}"), "n", &value));
  CHECK(json_read_string(value, tiny, sizeof(tiny)));
  CHECK_TEXT(tiny, "abc");
}

static void test_writer(void) {
  char text[64];
  char tiny[8];
  json_writer json;

  json_writer_init(&json, text, sizeof(text));
  json_write(&json, "{\"k\":");
  json_write_string(&json, "He said \"hi\\\"\n\xE2\x84\xA2");
  json_write(&json, ",\"n\":");
  json_write_integer(&json, -7);
  json_write(&json, ",\"b\":");
  json_write_boolean(&json, true);
  json_write(&json, "}");
  CHECK(!json.overflowed);
  CHECK_TEXT(text, "{\"k\":\"He said \\\"hi\\\\\\\"\\u000a\xE2\x84\xA2\",\"n\":-7,\"b\":true}");

  /* A buffer that is too small is reported, never silently cut. */
  json_writer_init(&json, tiny, sizeof(tiny));
  json_write_string(&json, "far too long");
  CHECK(json.overflowed);
}

static void test_arrays_and_booleans(void) {
  json_slice value;
  json_slice first;
  bool flag = false;
  char text[16];

  CHECK(json_array_first(slice(" [ {\"icon\":\"x.png\"}, 2 ]"), &first));
  CHECK(json_object_get(first, "icon", &value));
  CHECK(json_read_string(value, text, sizeof(text)));
  CHECK_TEXT(text, "x.png");
  CHECK(!json_array_first(slice("[]"), &first));
  CHECK(!json_array_first(slice("{}"), &first));

  CHECK(json_object_get(slice("{\"a\":true,\"b\":false,\"c\":1}"), "a", &value));
  CHECK(json_read_boolean(value, &flag) && flag);
  CHECK(json_object_get(slice("{\"a\":true,\"b\":false,\"c\":1}"), "b", &value));
  CHECK(json_read_boolean(value, &flag) && !flag);
  CHECK(json_object_get(slice("{\"a\":true,\"b\":false,\"c\":1}"), "c", &value));
  CHECK(!json_read_boolean(value, &flag));
}

void test_json(void) {
  test_object_lookup();
  test_null_is_not_a_number();
  test_truncated_document();
  test_unescape();
  test_writer();
  test_arrays_and_booleans();
}
