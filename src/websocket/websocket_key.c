#include "websocket/websocket_key.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <mbedtls/base64.h>
#include <mbedtls/sha1.h>

#define ACCEPT_GUID "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"
#define SHA1_SIZE 20

void websocket_key_generate(char key[WEBSOCKET_KEY_SIZE]) {
  unsigned char nonce[16];
  size_t length = 0;

  arc4random_buf(nonce, sizeof(nonce));
  mbedtls_base64_encode((unsigned char *)key, WEBSOCKET_KEY_SIZE, &length,
                        nonce, sizeof(nonce));
  key[length] = '\0';
}

void websocket_key_expected_accept(const char *key,
                                   char accept[WEBSOCKET_ACCEPT_SIZE]) {
  char challenge[WEBSOCKET_KEY_SIZE + sizeof(ACCEPT_GUID)];
  unsigned char digest[SHA1_SIZE];
  size_t length = 0;

  snprintf(challenge, sizeof(challenge), "%s%s", key, ACCEPT_GUID);
  mbedtls_sha1((const unsigned char *)challenge, strlen(challenge), digest);
  mbedtls_base64_encode((unsigned char *)accept, WEBSOCKET_ACCEPT_SIZE,
                        &length, digest, sizeof(digest));
  accept[length] = '\0';
}
