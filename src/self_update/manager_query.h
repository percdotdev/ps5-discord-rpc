#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * This payload's id in the repository catalogue (the "id" in repo.json).
 * It is how Payload Manager finds its copy, so it must never change.
 */
#define CATALOG_ID "ps5-discord-rpc"

/*
 * Writes "<endpoint>?slot=<slot>" with the slot key percent-encoded (slot
 * keys contain '/' and '@'). Returns false if it does not fit.
 */
bool manager_query_for_slot(char *query, size_t capacity,
                            const char *endpoint, const char *slot);
