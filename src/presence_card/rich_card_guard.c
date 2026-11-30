#include "presence_card/rich_card_guard.h"

#include "clock/clock.h"
#include "journal/journal.h"

#define SUSPICIOUS_WINDOW_MS 20000
#define MAX_STRIKES 2

void rich_card_guard_reset(rich_card_guard *guard) {
  guard->is_disabled = false;
  guard->strikes = 0;
  guard->sent_at_ms = 0;
}

bool rich_card_guard_allows(const rich_card_guard *guard) {
  return !guard->is_disabled;
}

void rich_card_guard_begin_session(rich_card_guard *guard) {
  guard->sent_at_ms = 0;
}

void rich_card_guard_note_sent(rich_card_guard *guard) {
  guard->sent_at_ms = clock_monotonic_ms();
}

void rich_card_guard_note_disconnect(rich_card_guard *guard) {
  bool right_after_card =
      guard->sent_at_ms != 0 &&
      clock_monotonic_ms() - guard->sent_at_ms < SUSPICIOUS_WINDOW_MS;

  if (!right_after_card) {
    guard->strikes = 0;
    return;
  }
  if (++guard->strikes >= MAX_STRIKES && !guard->is_disabled) {
    guard->is_disabled = true;
    journal_error("Discord keeps disconnecting after the detailed card; "
                  "using the plain card until the settings change");
  }
}
