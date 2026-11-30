#include "websocket/websocket_message.h"

#include <stdbool.h>
#include <string.h>

#include "websocket/websocket_frame.h"

#define FRAME_BODY_TIMEOUT_MS 30000
#define MAX_CONTROL_PAYLOAD 125
#define READ_CHUNK_SIZE 2048

typedef struct {
  bool final;
  uint8_t opcode;
  uint64_t length;
} frame_header;

typedef enum { READ_DONE, READ_TIMED_OUT, READ_FAILED } read_result;

/*
 * Reads exactly length bytes. Only the wait for the first byte uses
 * first_timeout_ms; once data flows, the rest must follow promptly.
 */
static read_result read_exact(tls_stream *stream, uint8_t *bytes,
                              size_t length, int first_timeout_ms) {
  size_t received = 0;

  while (received < length) {
    int timeout_ms = received == 0 ? first_timeout_ms : FRAME_BODY_TIMEOUT_MS;
    int count =
        tls_stream_read(stream, bytes + received, length - received, timeout_ms);

    if (count == TLS_STREAM_TIMEOUT) {
      return received == 0 ? READ_TIMED_OUT : READ_FAILED;
    }
    if (count < 0) {
      return READ_FAILED;
    }
    received += (size_t)count;
  }
  return READ_DONE;
}

static read_result read_frame_header(tls_stream *stream, frame_header *header,
                                     int timeout_ms) {
  uint8_t start[2];
  read_result result = read_exact(stream, start, sizeof(start), timeout_ms);
  if (result != READ_DONE) {
    return result;
  }

  bool masked = (start[1] & 0x80) != 0;
  size_t extended_size = 0;
  header->final = (start[0] & 0x80) != 0;
  header->opcode = start[0] & 0x0F;
  header->length = start[1] & 0x7F;

  if (header->length == 126) {
    extended_size = 2;
  } else if (header->length == 127) {
    extended_size = 8;
  }

  if (extended_size > 0) {
    uint8_t extended[8];
    if (read_exact(stream, extended, extended_size, FRAME_BODY_TIMEOUT_MS) !=
        READ_DONE) {
      return READ_FAILED;
    }
    header->length = 0;
    for (size_t i = 0; i < extended_size; i++) {
      header->length = (header->length << 8) | extended[i];
    }
  }

  /* Servers must never mask their frames (RFC 6455 section 5.1). */
  return masked ? READ_FAILED : READ_DONE;
}

static void message_reset(websocket_message *message) {
  message->head_length = 0;
  message->tail_length = 0;
  message->total_length = 0;
  message->close_code = 0;
  message->head[0] = '\0';
  message->tail[0] = '\0';
}

static void message_append(websocket_message *message, const uint8_t *bytes,
                           size_t length) {
  size_t head_room = WEBSOCKET_HEAD_CAPACITY - message->head_length;
  size_t to_head = length < head_room ? length : head_room;
  memcpy(message->head + message->head_length, bytes, to_head);
  message->head_length += to_head;
  message->head[message->head_length] = '\0';

  /* The tail always holds the most recent WEBSOCKET_TAIL_CAPACITY bytes. */
  if (length >= WEBSOCKET_TAIL_CAPACITY) {
    memcpy(message->tail, bytes + length - WEBSOCKET_TAIL_CAPACITY,
           WEBSOCKET_TAIL_CAPACITY);
    message->tail_length = WEBSOCKET_TAIL_CAPACITY;
  } else {
    size_t room = WEBSOCKET_TAIL_CAPACITY - length;
    size_t kept = message->tail_length < room ? message->tail_length : room;
    memmove(message->tail, message->tail + message->tail_length - kept, kept);
    memcpy(message->tail + kept, bytes, length);
    message->tail_length = kept + length;
  }
  message->tail[message->tail_length] = '\0';
  message->total_length += length;
}

static read_result read_data_payload(tls_stream *stream, uint64_t length,
                                     websocket_message *message) {
  uint8_t chunk[READ_CHUNK_SIZE];

  while (length > 0) {
    size_t wanted = length < sizeof(chunk) ? (size_t)length : sizeof(chunk);
    if (read_exact(stream, chunk, wanted, FRAME_BODY_TIMEOUT_MS) != READ_DONE) {
      return READ_FAILED;
    }
    message_append(message, chunk, wanted);
    length -= wanted;
  }
  return READ_DONE;
}

static read_result read_control_payload(tls_stream *stream, uint64_t length,
                                        uint8_t *payload) {
  if (length > MAX_CONTROL_PAYLOAD) {
    return READ_FAILED;
  }
  if (length == 0) {
    return READ_DONE;
  }
  return read_exact(stream, payload, (size_t)length, FRAME_BODY_TIMEOUT_MS);
}

static void answer_close(tls_stream *stream, const uint8_t *payload,
                         uint64_t length, websocket_message *message) {
  size_t echoed = 0;
  if (length >= 2) {
    message->close_code = (uint16_t)((payload[0] << 8) | payload[1]);
    echoed = 2;
  }
  websocket_frame_send(stream, WEBSOCKET_CLOSE, payload, echoed);
}

websocket_receive_result websocket_message_receive(tls_stream *stream,
                                                   websocket_message *message,
                                                   int timeout_ms) {
  bool message_started = false;
  message_reset(message);

  for (;;) {
    frame_header header;
    uint8_t control[MAX_CONTROL_PAYLOAD];
    int wait_ms = message_started ? FRAME_BODY_TIMEOUT_MS : timeout_ms;

    read_result result = read_frame_header(stream, &header, wait_ms);
    if (result == READ_TIMED_OUT && !message_started) {
      return WEBSOCKET_RECEIVE_TIMEOUT;
    }
    if (result != READ_DONE) {
      return WEBSOCKET_RECEIVE_FAILED;
    }

    switch (header.opcode) {
      case WEBSOCKET_TEXT:
      case WEBSOCKET_BINARY:
      case WEBSOCKET_CONTINUATION:
        if (read_data_payload(stream, header.length, message) != READ_DONE) {
          return WEBSOCKET_RECEIVE_FAILED;
        }
        if (header.final) {
          return WEBSOCKET_RECEIVE_MESSAGE;
        }
        message_started = true;
        break;

      case WEBSOCKET_PING:
      case WEBSOCKET_PONG:
      case WEBSOCKET_CLOSE:
        if (read_control_payload(stream, header.length, control) != READ_DONE) {
          return WEBSOCKET_RECEIVE_FAILED;
        }
        if (header.opcode == WEBSOCKET_CLOSE) {
          answer_close(stream, control, header.length, message);
          return WEBSOCKET_RECEIVE_CLOSED;
        }
        if (header.opcode == WEBSOCKET_PING) {
          websocket_frame_send(stream, WEBSOCKET_PONG, control,
                               (size_t)header.length);
        }
        break;

      default:
        return WEBSOCKET_RECEIVE_FAILED;
    }
  }
}
