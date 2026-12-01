#include "play_history/play_history.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "clock/clock.h"
#include "play_history/play_history_file.h"
#include "storage/file_contents.h"

#define FILE_CAPACITY (PLAY_HISTORY_CAPACITY * 192)
#define SAVE_INTERVAL_MS 60000

/* A longer gap means the console slept or the daemon was not checking. */
#define LONGEST_COUNTED_GAP_MS (10 * 60 * 1000)

static pthread_mutex_t history_lock = PTHREAD_MUTEX_INITIALIZER;
static play_history_table history;
static char running_title_id[TITLE_ID_SIZE];
static long long noted_at_ms;   /* monotonic time of the last report */
static long long uncounted_ms;  /* played time not yet a whole second */
static long long saved_at_ms;

static void save(long long now_ms) {
  char *text = malloc(FILE_CAPACITY);
  size_t length = text ? play_history_file_format(&history, text, FILE_CAPACITY)
                       : 0;
  FILE *file = length > 0 ? fopen(PLAY_HISTORY_PATH, "w") : NULL;

  if (file) {
    fwrite(text, 1, length, file);
    fclose(file);
  }
  free(text);
  saved_at_ms = now_ms;
}

void play_history_load(void) {
  size_t size = 0;
  char *text = file_contents_read(PLAY_HISTORY_PATH, FILE_CAPACITY, &size);
  if (!text) {
    return;
  }

  pthread_mutex_lock(&history_lock);
  play_history_file_parse(text, &history);
  pthread_mutex_unlock(&history_lock);
  free(text);
}

/* Whole seconds played since the last report of the same game. */
static long long seconds_since_last_report(long long now_ms) {
  long long gap_ms = now_ms - noted_at_ms;
  if (gap_ms <= 0 || gap_ms > LONGEST_COUNTED_GAP_MS) {
    return 0;
  }

  uncounted_ms += gap_ms;
  long long seconds = uncounted_ms / 1000;
  uncounted_ms %= 1000;
  return seconds;
}

void play_history_note_running(const char *title_id, const char *name) {
  long long now_ms = clock_monotonic_ms();
  pthread_mutex_lock(&history_lock);

  bool is_same_game = strcmp(running_title_id, title_id) == 0;
  if (!is_same_game) {
    snprintf(running_title_id, sizeof(running_title_id), "%s", title_id);
    uncounted_ms = 0;
  }

  if (title_id[0] != '\0') {
    long long seconds = is_same_game ? seconds_since_last_report(now_ms) : 0;
    play_history_table_add(&history, title_id, name, seconds,
                           clock_unix_ms() / 1000);
  }
  noted_at_ms = now_ms;

  if (!is_same_game || now_ms - saved_at_ms >= SAVE_INTERVAL_MS) {
    save(now_ms);
  }
  pthread_mutex_unlock(&history_lock);
}

void play_history_read(play_history_table *table) {
  pthread_mutex_lock(&history_lock);
  *table = history;
  pthread_mutex_unlock(&history_lock);
}
