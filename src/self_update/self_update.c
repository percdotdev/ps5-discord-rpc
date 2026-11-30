#include "self_update/self_update.h"

#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "clock/clock.h"
#include "journal/journal.h"
#include "self_update/manager_answer.h"
#include "self_update/manager_query.h"
#include "self_update/payload_manager.h"
#include "self_update/update_board.h"
#include "toast/toast.h"

#define REQUEST_POLL_MS 500
#define FIRST_CHECK_DELAY_MS (20 * 1000)    /* let Payload Manager start */
#define CHECK_INTERVAL_MS (30 * 60 * 1000)  /* the manager caches for 3 h */
#define TAKEOVER_GRACE_MS (20 * 1000)
#define QUERY_CAPACITY 384

typedef enum { WANTS_NOTHING, WANTS_CHECK, WANTS_INSTALL } user_request;

static pthread_mutex_t request_lock = PTHREAD_MUTEX_INITIALIZER;
static user_request pending = WANTS_NOTHING;

/* Only the worker thread touches these. */
static char managed_slot[MANAGER_SLOT_SIZE];
static char announced_version[MANAGER_VERSION_SIZE];

static void ask(user_request wanted) {
  pthread_mutex_lock(&request_lock);
  if (wanted > pending) {
    pending = wanted;
  }
  pthread_mutex_unlock(&request_lock);
}

static user_request take_request(void) {
  pthread_mutex_lock(&request_lock);
  user_request wanted = pending;
  pending = WANTS_NOTHING;
  pthread_mutex_unlock(&request_lock);
  return wanted;
}

/* Tells the user about a new version once, not on every check. */
static void announce(const char *version) {
  if (strcmp(announced_version, version) == 0) {
    return;
  }
  snprintf(announced_version, sizeof(announced_version), "%s", version);
  journal_info("update: version %s is available", version);
  toast_show("Discord RPC: version %s is available, update from the "
             "control panel", version);
}

/* False if Payload Manager's API cannot be used; the board says why. */
static bool manager_is_usable(void) {
  char answer[PAYLOAD_MANAGER_ANSWER_CAPACITY];
  bool is_enabled = false;

  int length = payload_manager_request("GET", "info", answer, sizeof(answer));
  if (length < 0 ||
      !manager_answer_info(answer, (size_t)length, &is_enabled)) {
    update_board_set_state(UPDATE_NO_MANAGER);
    return false;
  }
  if (!is_enabled) {
    update_board_set_state(UPDATE_API_DISABLED);
    return false;
  }
  return true;
}

static void publish(const manager_status *status) {
  update_board_set_versions(status->installed_version,
                            status->latest_version);
  snprintf(managed_slot, sizeof(managed_slot), "%s", status->slot);

  if (!status->installed) {
    update_board_set_state(UPDATE_NOT_MANAGED);
  } else if (status->update_available) {
    update_board_set_state(UPDATE_AVAILABLE);
    announce(status->latest_version);
  } else if (status->stale) {
    update_board_set_state(UPDATE_UNCHECKED);
  } else {
    update_board_set_state(UPDATE_CURRENT);
  }
}

static void check(bool with_fresh_catalog) {
  char answer[PAYLOAD_MANAGER_ANSWER_CAPACITY];
  manager_status status;

  if (!manager_is_usable()) {
    return;
  }

  int length = payload_manager_request(
      "GET",
      with_fresh_catalog ? "status?id=" CATALOG_ID "&refresh=1"
                         : "status?id=" CATALOG_ID,
      answer, sizeof(answer));
  if (length < 0 ||
      !manager_answer_status(answer, (size_t)length, &status)) {
    update_board_set_state(UPDATE_UNCHECKED);
    return;
  }
  publish(&status);
}

static void fail(const char *error) {
  static const struct {
    const char *error;
    const char *problem;
  } known[] = {
      {"busy", "Payload Manager is installing something else. Try again "
               "in a moment."},
      {"download_failed", "The new version could not be downloaded. "
                          "Nothing was changed."},
      {"api_disabled", "Turn on the Payload API in Payload Manager's "
                       "settings, then try again."},
      {"launch_failed", "The new version is installed but did not start. "
                        "Start it from Payload Manager."},
      {"source_removed", "The source this payload came from was removed "
                         "from Payload Manager."},
      {"not_in_catalog", "The source this payload came from no longer "
                         "lists it."},
      {"no_answer", "Payload Manager stopped answering. Nothing was "
                    "changed."},
  };
  char problem[160];

  journal_error("update: failed (%s)", error);
  for (size_t index = 0; index < sizeof(known) / sizeof(known[0]); index++) {
    if (strcmp(known[index].error, error) == 0) {
      update_board_fail(known[index].problem);
      return;
    }
  }
  snprintf(problem, sizeof(problem), "Payload Manager could not update (%s).",
           error);
  update_board_fail(problem);
}

/*
 * Sends a POST that names the managed copy. Returns false after reporting
 * the failure on the board; on success `answer` holds the manager's JSON.
 */
static bool act_on_slot(const char *endpoint, char *answer, size_t capacity) {
  char query[QUERY_CAPACITY];
  char error[MANAGER_ERROR_SIZE];

  if (!manager_query_for_slot(query, sizeof(query), endpoint, managed_slot)) {
    fail("bad_slot");
    return false;
  }
  int length = payload_manager_request("POST", query, answer, capacity);
  if (length < 0) {
    fail("no_answer");
    return false;
  }

  manager_answer_error(answer, (size_t)length, error, sizeof(error));
  if (error[0] != '\0') {
    fail(error);
    return false;
  }
  return true;
}

static void install(void) {
  char answer[PAYLOAD_MANAGER_ANSWER_CAPACITY];
  bool was_updated = false;

  if (managed_slot[0] == '\0') {
    check(false);
    if (managed_slot[0] == '\0') {
      return; /* nothing the manager could update */
    }
  }

  journal_info("update: asking Payload Manager to install the new version");
  if (!act_on_slot("update", answer, sizeof(answer))) {
    return;
  }
  manager_answer_update(answer, strlen(answer), &was_updated, managed_slot,
                        sizeof(managed_slot));
  if (!was_updated) {
    journal_info("update: already on the newest version");
    check(false);
    return;
  }

  /* The new copy asks this one to stop as soon as it starts. */
  update_board_set_state(UPDATE_RESTARTING);
  journal_info("update: installed, starting the new version");
  if (!act_on_slot("launch", answer, sizeof(answer))) {
    return;
  }

  clock_sleep_ms(TAKEOVER_GRACE_MS);
  journal_error("update: the new version did not take over");
  update_board_fail("The new version is installed but this one is still "
                    "running. Restart the console to switch.");
}

static void *work(void *unused) {
  (void)unused;
  long long next_check_ms = clock_monotonic_ms() + FIRST_CHECK_DELAY_MS;

  for (;;) {
    clock_sleep_ms(REQUEST_POLL_MS);
    user_request wanted = take_request();
    bool is_due = clock_monotonic_ms() >= next_check_ms;

    if (wanted == WANTS_INSTALL) {
      install();
    } else if (wanted == WANTS_CHECK) {
      check(true);
    } else if (is_due) {
      check(false);
    } else {
      continue;
    }
    next_check_ms = clock_monotonic_ms() + CHECK_INTERVAL_MS;
  }
}

void self_update_start(void) {
  pthread_t worker;

  if (pthread_create(&worker, NULL, work, NULL) != 0) {
    journal_error("update: could not start the update worker");
    return;
  }
  pthread_detach(worker);
}

/* The board changes at once, so the panel shows the request was heard. */
void self_update_check_now(void) {
  update_board_set_state(UPDATE_CHECKING);
  ask(WANTS_CHECK);
}

void self_update_install(void) {
  update_board_set_state(UPDATE_INSTALLING);
  ask(WANTS_INSTALL);
}
