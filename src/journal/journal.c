#include "journal/journal.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "storage/data_directory.h"

#define LOG_PATH DATA_DIRECTORY "/rpc.log"
#define ROTATED_LOG_PATH DATA_DIRECTORY "/rpc.log.1"
#define MAX_LOG_BYTES (256 * 1024)

static pthread_mutex_t journal_lock = PTHREAD_MUTEX_INITIALIZER;

static void rotate_if_too_large(void) {
  struct stat info;
  if (stat(LOG_PATH, &info) == 0 && info.st_size > MAX_LOG_BYTES) {
    rename(LOG_PATH, ROTATED_LOG_PATH);
  }
}

static void write_timestamp(FILE *file) {
  time_t now = time(NULL);
  struct tm utc;
  char text[32] = "unknown-time";

  if (gmtime_r(&now, &utc)) {
    strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &utc);
  }
  fprintf(file, "%s UTC ", text);
}

size_t journal_read_recent(char *text, size_t capacity) {
  size_t length = 0;
  text[0] = '\0';

  pthread_mutex_lock(&journal_lock);
  FILE *file = fopen(LOG_PATH, "r");
  if (file) {
    bool skipped = fseek(file, -(long)(capacity - 1), SEEK_END) == 0;
    if (!skipped) {
      rewind(file); /* the file is shorter than the buffer */
    }
    length = fread(text, 1, capacity - 1, file);
    text[length] = '\0';
    fclose(file);

    /* Drop the partial first line left by seeking into the middle. */
    char *first_line = skipped ? strchr(text, '\n') : NULL;
    if (first_line) {
      length -= (size_t)(first_line + 1 - text);
      memmove(text, first_line + 1, length + 1);
    }
  }
  pthread_mutex_unlock(&journal_lock);
  return length;
}

void journal_write(const char *level, const char *format, ...) {
  pthread_mutex_lock(&journal_lock);
  rotate_if_too_large();

  FILE *file = fopen(LOG_PATH, "a");
  if (file) {
    va_list arguments;
    write_timestamp(file);
    fprintf(file, "[%s] ", level);
    va_start(arguments, format);
    vfprintf(file, format, arguments);
    va_end(arguments);
    fputc('\n', file);
    fclose(file);
  }

  pthread_mutex_unlock(&journal_lock);
}
