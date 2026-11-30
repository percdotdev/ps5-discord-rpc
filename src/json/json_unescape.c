#include "json/json_unescape.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static int hex_digit(char character) {
  if (character >= '0' && character <= '9') return character - '0';
  if (character >= 'a' && character <= 'f') return character - 'a' + 10;
  if (character >= 'A' && character <= 'F') return character - 'A' + 10;
  return -1;
}

static bool read_hex4(const char *cursor, const char *end, uint32_t *unit) {
  if (end - cursor < 4) {
    return false;
  }
  *unit = 0;
  for (int i = 0; i < 4; i++) {
    int digit = hex_digit(cursor[i]);
    if (digit < 0) {
      return false;
    }
    *unit = (*unit << 4) | (uint32_t)digit;
  }
  return true;
}

static size_t encode_utf8(uint32_t code_point, char encoded[4]) {
  if (code_point < 0x80) {
    encoded[0] = (char)code_point;
    return 1;
  }
  if (code_point < 0x800) {
    encoded[0] = (char)(0xC0 | (code_point >> 6));
    encoded[1] = (char)(0x80 | (code_point & 0x3F));
    return 2;
  }
  if (code_point < 0x10000) {
    encoded[0] = (char)(0xE0 | (code_point >> 12));
    encoded[1] = (char)(0x80 | ((code_point >> 6) & 0x3F));
    encoded[2] = (char)(0x80 | (code_point & 0x3F));
    return 3;
  }
  encoded[0] = (char)(0xF0 | (code_point >> 18));
  encoded[1] = (char)(0x80 | ((code_point >> 12) & 0x3F));
  encoded[2] = (char)(0x80 | ((code_point >> 6) & 0x3F));
  encoded[3] = (char)(0x80 | (code_point & 0x3F));
  return 4;
}

/* Reads \uXXXX (cursor is at the first hex digit), joining surrogate pairs. */
static const char *read_unicode_escape(const char *cursor, const char *end,
                                       uint32_t *code_point) {
  uint32_t high;
  if (!read_hex4(cursor, end, &high)) {
    return NULL;
  }
  cursor += 4;
  *code_point = high;

  uint32_t low;
  bool is_high_surrogate = high >= 0xD800 && high <= 0xDBFF;
  if (is_high_surrogate && end - cursor >= 6 && cursor[0] == '\\' &&
      cursor[1] == 'u' && read_hex4(cursor + 2, end, &low) && low >= 0xDC00 &&
      low <= 0xDFFF) {
    *code_point = 0x10000 + ((high - 0xD800) << 10) + (low - 0xDC00);
    cursor += 6;
  }
  return cursor;
}

static char simple_escape(char escaped) {
  switch (escaped) {
    case 'n': return '\n';
    case 't': return '\t';
    case 'r': return '\r';
    case 'b': return '\b';
    case 'f': return '\f';
    default: return escaped; /* covers \" \\ and \/ */
  }
}

/* Length of the UTF-8 sequence that starts with this byte. */
static size_t utf8_sequence_length(unsigned char lead) {
  if (lead >= 0xF0) return 4;
  if (lead >= 0xE0) return 3;
  if (lead >= 0xC0) return 2;
  return 1;
}

void json_unescape(const char *cursor, const char *end, char *text,
                   size_t capacity) {
  size_t used = 0;

  while (cursor < end) {
    char encoded[4];
    size_t length;

    if (*cursor != '\\') {
      length = utf8_sequence_length((unsigned char)*cursor);
      if ((size_t)(end - cursor) < length) {
        break;
      }
      memcpy(encoded, cursor, length);
      cursor += length;
    } else if (end - cursor >= 2 && cursor[1] == 'u') {
      uint32_t code_point;
      cursor = read_unicode_escape(cursor + 2, end, &code_point);
      if (!cursor) {
        break;
      }
      length = encode_utf8(code_point, encoded);
    } else if (end - cursor >= 2) {
      encoded[0] = simple_escape(cursor[1]);
      length = 1;
      cursor += 2;
    } else {
      break;
    }

    if (used + length >= capacity) {
      break;
    }
    memcpy(text + used, encoded, length);
    used += length;
  }

  text[used] = '\0';
}
