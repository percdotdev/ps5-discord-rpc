#pragma once

#include <stdbool.h>

/*
 * What the Discord profile should show. Empty strings are left out of the
 * activity. Images are Discord asset references ("mp:external/...").
 */
typedef struct {
  bool has_activity;       /* false clears the "Playing ..." card */
  char activity_name[128]; /* the game title */
  char application_id[24];
  char details[128]; /* first line under the title */
  char state[128];   /* second line under the title */
  char large_image[512];
  char large_text[128]; /* tooltip of the large image */
  char small_image[512];
  char small_text[64];
  bool has_start_time;     /* true shows the elapsed-time counter */
  long long started_at_ms; /* Unix epoch, milliseconds */
} presence;
