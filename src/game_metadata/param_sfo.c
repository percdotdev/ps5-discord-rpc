#include "game_metadata/param_sfo.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "storage/file_contents.h"

#define MAX_PARAM_SFO_BYTES (256 * 1024)
#define SFO_MAGIC "\0PSF"
#define SFO_HEADER_SIZE 20
#define SFO_ENTRY_SIZE 16
#define TITLE_KEY "TITLE"

/*
 * SFO layout (little endian):
 *   header: magic[4] version[4] key_table[4] data_table[4] entry_count[4]
 *   entry:  key_offset[2] format[2] length[4] max_length[4] data_offset[4]
 */
static uint32_t read_u16(const uint8_t *bytes) {
  return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8);
}

static uint32_t read_u32(const uint8_t *bytes) {
  return read_u16(bytes) | (read_u16(bytes + 2) << 16);
}

static bool key_is_title(const uint8_t *sfo, size_t size, size_t key_offset) {
  size_t key_size = sizeof(TITLE_KEY); /* includes the terminating NUL */
  return key_offset + key_size <= size &&
         memcmp(sfo + key_offset, TITLE_KEY, key_size) == 0;
}

static bool find_title(const uint8_t *sfo, size_t size, char *title,
                       size_t capacity) {
  if (size < SFO_HEADER_SIZE || memcmp(sfo, SFO_MAGIC, 4) != 0) {
    return false;
  }

  size_t key_table = read_u32(sfo + 8);
  size_t data_table = read_u32(sfo + 12);
  size_t entry_count = read_u32(sfo + 16);

  for (size_t i = 0; i < entry_count; i++) {
    size_t entry_offset = SFO_HEADER_SIZE + i * SFO_ENTRY_SIZE;
    if (entry_offset + SFO_ENTRY_SIZE > size) {
      return false;
    }

    const uint8_t *entry = sfo + entry_offset;
    size_t key_offset = key_table + read_u16(entry);
    size_t data_length = read_u32(entry + 4);
    size_t data_offset = data_table + read_u32(entry + 12);

    if (!key_is_title(sfo, size, key_offset)) {
      continue;
    }
    if (data_offset >= size || data_length > size - data_offset) {
      return false;
    }

    snprintf(title, capacity, "%.*s", (int)data_length,
             (const char *)sfo + data_offset);
    return title[0] != '\0';
  }
  return false;
}

bool param_sfo_read_title(const char *path, char *title, size_t capacity) {
  size_t size;
  char *contents = file_contents_read(path, MAX_PARAM_SFO_BYTES, &size);
  if (!contents) {
    return false;
  }

  bool found = find_title((const uint8_t *)contents, size, title, capacity);
  free(contents);
  return found;
}
