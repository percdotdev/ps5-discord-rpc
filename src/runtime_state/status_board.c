#include "runtime_state/status_board.h"

#include <pthread.h>
#include <stdio.h>

static pthread_mutex_t board_lock = PTHREAD_MUTEX_INITIALIZER;
static status_snapshot board;

void status_board_init(long long started_at_ms, const char *firmware) {
  pthread_mutex_lock(&board_lock);
  board.started_at_ms = started_at_ms;
  snprintf(board.firmware, sizeof(board.firmware), "%s", firmware);
  pthread_mutex_unlock(&board_lock);
}

void status_board_set_link(link_state link) {
  pthread_mutex_lock(&board_lock);
  board.link = link;
  pthread_mutex_unlock(&board_lock);
}

void status_board_set_game(bool is_playing, const char *title_id,
                           const char *name) {
  pthread_mutex_lock(&board_lock);
  board.is_playing = is_playing;
  snprintf(board.title_id, sizeof(board.title_id), "%s", title_id);
  snprintf(board.game_name, sizeof(board.game_name), "%s", name);
  pthread_mutex_unlock(&board_lock);
}

void status_board_set_cover_url(const char *cover_url) {
  pthread_mutex_lock(&board_lock);
  snprintf(board.cover_url, sizeof(board.cover_url), "%s", cover_url);
  pthread_mutex_unlock(&board_lock);
}

void status_board_set_presence(const presence *shown) {
  pthread_mutex_lock(&board_lock);
  board.shown = *shown;
  pthread_mutex_unlock(&board_lock);
}

void status_board_read(status_snapshot *snapshot) {
  pthread_mutex_lock(&board_lock);
  *snapshot = board;
  pthread_mutex_unlock(&board_lock);
}

const char *link_state_name(link_state link) {
  switch (link) {
    case LINK_NEEDS_TOKEN: return "needs_token";
    case LINK_CONNECTING: return "connecting";
    case LINK_CONNECTED: return "connected";
    case LINK_RECONNECTING: return "reconnecting";
    case LINK_TOKEN_REJECTED: return "token_rejected";
    case LINK_OFFLINE: return "offline";
    default: return "starting";
  }
}
