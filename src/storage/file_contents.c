#include "storage/file_contents.h"

#include <stdio.h>
#include <stdlib.h>

char *file_contents_read(const char *path, size_t max_size, size_t *size) {
  FILE *file = fopen(path, "rb");
  if (!file) {
    return NULL;
  }

  char *contents = malloc(max_size + 1);
  size_t length = contents ? fread(contents, 1, max_size + 1, file) : 0;
  fclose(file);

  if (length == 0 || length > max_size) {
    free(contents);
    return NULL;
  }

  contents[length] = '\0';
  *size = length;
  return contents;
}
