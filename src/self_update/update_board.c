#include "self_update/update_board.h"

#include <pthread.h>
#include <stdio.h>

static pthread_mutex_t board_lock = PTHREAD_MUTEX_INITIALIZER;
static update_snapshot board;

void update_board_set_state(update_state state) {
  pthread_mutex_lock(&board_lock);
  board.state = state;
  board.problem[0] = '\0';
  pthread_mutex_unlock(&board_lock);
}

void update_board_set_versions(const char *installed, const char *latest) {
  pthread_mutex_lock(&board_lock);
  snprintf(board.installed_version, sizeof(board.installed_version), "%s",
           installed);
  snprintf(board.latest_version, sizeof(board.latest_version), "%s", latest);
  pthread_mutex_unlock(&board_lock);
}

void update_board_fail(const char *problem) {
  pthread_mutex_lock(&board_lock);
  board.state = UPDATE_FAILED;
  snprintf(board.problem, sizeof(board.problem), "%s", problem);
  pthread_mutex_unlock(&board_lock);
}

void update_board_read(update_snapshot *snapshot) {
  pthread_mutex_lock(&board_lock);
  *snapshot = board;
  pthread_mutex_unlock(&board_lock);
}

const char *update_state_name(update_state state) {
  switch (state) {
    case UPDATE_NO_MANAGER: return "no_manager";
    case UPDATE_API_DISABLED: return "api_disabled";
    case UPDATE_NOT_MANAGED: return "not_managed";
    case UPDATE_CHECKING: return "checking";
    case UPDATE_UNCHECKED: return "unchecked";
    case UPDATE_CURRENT: return "current";
    case UPDATE_AVAILABLE: return "available";
    case UPDATE_INSTALLING: return "installing";
    case UPDATE_RESTARTING: return "restarting";
    case UPDATE_FAILED: return "failed";
    default: return "unknown";
  }
}
