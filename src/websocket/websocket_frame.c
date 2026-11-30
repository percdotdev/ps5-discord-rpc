#include "websocket/websocket_frame.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define FINAL_FRAME_BIT 0x80
#define MASKED_BIT 0x80
#define MASK_SIZE 4
#define MAX_HEADER_SIZE (2 + 8 + MASK_SIZE)

static size_t write_length(uint8_t *header, size_t length) {
  if (length < 126) {
    header[1] = MASKED_BIT | (uint8_t)length;
    return 2;
  }
  if (length <= 0xFFFF) {
    header[1] = MASKED_BIT | 126;
    header[2] = (uint8_t)(length >> 8);
    header[3] = (uint8_t)length;
    return 4;
  }

  header[1] = MASKED_BIT | 127;
  for (int i = 0; i < 8; i++) {
    header[2 + i] = (uint8_t)((uint64_t)length >> (8 * (7 - i)));
  }
  return 10;
}

int websocket_frame_send(tls_stream *stream, websocket_opcode opcode,
                         const void *payload, size_t length) {
  uint8_t *frame = malloc(MAX_HEADER_SIZE + length);
  if (!frame) {
    return -1;
  }

  frame[0] = FINAL_FRAME_BIT | (uint8_t)opcode;
  size_t header_size = write_length(frame, length);

  uint8_t *mask = frame + header_size;
  arc4random_buf(mask, MASK_SIZE);

  uint8_t *masked = mask + MASK_SIZE;
  const uint8_t *plain = payload;
  for (size_t i = 0; i < length; i++) {
    masked[i] = plain[i] ^ mask[i % MASK_SIZE];
  }

  int result =
      tls_stream_write(stream, frame, header_size + MASK_SIZE + length);
  free(frame);
  return result;
}

int websocket_frame_send_text(tls_stream *stream, const char *text) {
  return websocket_frame_send(stream, WEBSOCKET_TEXT, text, strlen(text));
}
