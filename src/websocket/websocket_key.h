#pragma once

#define WEBSOCKET_KEY_SIZE 32    /* base64 of 16 bytes, plus NUL */
#define WEBSOCKET_ACCEPT_SIZE 32 /* base64 of a SHA-1 digest, plus NUL */

/* Generates a random Sec-WebSocket-Key (16 random bytes, base64). */
void websocket_key_generate(char key[WEBSOCKET_KEY_SIZE]);

/* Computes the Sec-WebSocket-Accept value the server must answer with. */
void websocket_key_expected_accept(const char *key,
                                   char accept[WEBSOCKET_ACCEPT_SIZE]);
