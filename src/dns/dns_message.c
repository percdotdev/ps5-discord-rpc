#include "dns/dns_message.h"

#include <string.h>

#define HEADER_SIZE 12
#define MAX_LABEL_LENGTH 63
#define TYPE_A 1
#define CLASS_IN 1
#define FLAG_RECURSION_DESIRED 0x01
#define FLAG_IS_RESPONSE 0x80
#define RCODE_MASK 0x0F
#define COMPRESSION_MASK 0xC0

static uint16_t read_u16(const uint8_t *bytes) {
  return (uint16_t)((bytes[0] << 8) | bytes[1]);
}

static void write_u16(uint8_t *bytes, uint16_t value) {
  bytes[0] = (uint8_t)(value >> 8);
  bytes[1] = (uint8_t)value;
}

size_t dns_message_write_query(uint8_t *message, size_t capacity,
                               uint16_t query_id, const char *host) {
  size_t host_length = strlen(host);
  /* header + length-prefixed labels + root + type + class */
  if (host_length == 0 || HEADER_SIZE + host_length + 2 + 4 > capacity) {
    return 0;
  }

  memset(message, 0, HEADER_SIZE);
  write_u16(message, query_id);
  message[2] = FLAG_RECURSION_DESIRED;
  write_u16(message + 4, 1); /* one question */

  size_t used = HEADER_SIZE;
  for (const char *label = host; *label;) {
    size_t length = strcspn(label, ".");
    if (length == 0 || length > MAX_LABEL_LENGTH) {
      return 0;
    }
    message[used++] = (uint8_t)length;
    memcpy(message + used, label, length);
    used += length;
    label += length;
    if (*label == '.') {
      label++;
    }
  }

  message[used++] = 0; /* root label */
  write_u16(message + used, TYPE_A);
  write_u16(message + used + 2, CLASS_IN);
  return used + 4;
}

/* Skips a (possibly compressed) name. Returns the new offset, or 0. */
static size_t skip_name(const uint8_t *message, size_t size, size_t offset) {
  while (offset < size) {
    uint8_t length = message[offset];
    if ((length & COMPRESSION_MASK) == COMPRESSION_MASK) {
      return offset + 2 <= size ? offset + 2 : 0;
    }
    if (length == 0) {
      return offset + 1;
    }
    offset += 1 + (size_t)length;
  }
  return 0;
}

bool dns_message_read_address(const uint8_t *message, size_t size,
                              uint16_t query_id, uint8_t address[4]) {
  if (size < HEADER_SIZE || read_u16(message) != query_id ||
      !(message[2] & FLAG_IS_RESPONSE) || (message[3] & RCODE_MASK) != 0) {
    return false;
  }

  size_t questions = read_u16(message + 4);
  size_t answers = read_u16(message + 6);
  size_t offset = HEADER_SIZE;

  for (size_t i = 0; i < questions; i++) {
    offset = skip_name(message, size, offset);
    if (offset == 0 || offset + 4 > size) {
      return false;
    }
    offset += 4; /* type + class */
  }

  for (size_t i = 0; i < answers; i++) {
    offset = skip_name(message, size, offset);
    /* type[2] class[2] ttl[4] data_length[2] */
    if (offset == 0 || offset + 10 > size) {
      return false;
    }

    uint16_t type = read_u16(message + offset);
    uint16_t record_class = read_u16(message + offset + 2);
    size_t data_length = read_u16(message + offset + 8);
    offset += 10;
    if (offset + data_length > size) {
      return false;
    }

    if (type == TYPE_A && record_class == CLASS_IN && data_length == 4) {
      memcpy(address, message + offset, 4);
      return true;
    }
    offset += data_length; /* e.g. a CNAME on the way to the address */
  }
  return false;
}
