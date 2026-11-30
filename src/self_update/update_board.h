#pragma once

#include "self_update/manager_answer.h"

/*
 * Where the self-update stands, published by the update worker and read
 * by the control panel.
 */
typedef enum {
  UPDATE_UNKNOWN,      /* not checked yet */
  UPDATE_NO_MANAGER,   /* Payload Manager is not running, or too old */
  UPDATE_API_DISABLED, /* the user turned its Payload API off */
  UPDATE_NOT_MANAGED,  /* this payload was not installed through it */
  UPDATE_CHECKING,
  UPDATE_UNCHECKED,    /* the catalogue could not be reached */
  UPDATE_CURRENT,
  UPDATE_AVAILABLE,
  UPDATE_INSTALLING,
  UPDATE_RESTARTING,   /* the new version is taking over */
  UPDATE_FAILED,
} update_state;

typedef struct {
  update_state state;
  char installed_version[MANAGER_VERSION_SIZE];
  char latest_version[MANAGER_VERSION_SIZE];
  char problem[160]; /* why it failed, in words for the user */
} update_snapshot;

void update_board_set_state(update_state state);
void update_board_set_versions(const char *installed, const char *latest);
void update_board_fail(const char *problem);
void update_board_read(update_snapshot *snapshot);

/* Short machine-readable name, e.g. "available". */
const char *update_state_name(update_state state);
