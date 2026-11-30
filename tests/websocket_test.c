#include "check.h"
#include "websocket/websocket_key.h"

void test_websocket(void) {
  char key[WEBSOCKET_KEY_SIZE];
  char other_key[WEBSOCKET_KEY_SIZE];
  char accept[WEBSOCKET_ACCEPT_SIZE];

  /* The worked example from RFC 6455, section 1.3. */
  websocket_key_expected_accept("dGhlIHNhbXBsZSBub25jZQ==", accept);
  CHECK_TEXT(accept, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");

  websocket_key_generate(key);
  websocket_key_generate(other_key);
  CHECK(strlen(key) == 24); /* base64 of 16 bytes */
  CHECK(key[22] == '=' && key[23] == '=');
  CHECK(strcmp(key, other_key) != 0);
}
