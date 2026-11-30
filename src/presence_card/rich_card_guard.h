#pragma once

#include <stdbool.h>

/*
 * Safety net for the detailed card (text lines and artwork).
 *
 * If Discord drops the connection right after a detailed card is sent,
 * twice in a row, the daemon stops sending details and falls back to the
 * plain card, which is known to work. Changing the settings gives the
 * detailed card another chance. Zero-initialise before first use.
 */
typedef struct {
  bool is_disabled;
  int strikes;
  long long sent_at_ms; /* monotonic; 0 = nothing sent this session */
} rich_card_guard;

void rich_card_guard_reset(rich_card_guard *guard);
bool rich_card_guard_allows(const rich_card_guard *guard);
void rich_card_guard_begin_session(rich_card_guard *guard);
void rich_card_guard_note_sent(rich_card_guard *guard);
void rich_card_guard_note_disconnect(rich_card_guard *guard);
