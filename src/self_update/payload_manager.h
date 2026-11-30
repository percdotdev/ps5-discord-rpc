#pragma once

#include <stddef.h>

#define PAYLOAD_MANAGER_ANSWER_CAPACITY 4096

/*
 * Sends one request to PS5 Payload Manager's Payload API on this console
 * (http://127.0.0.1:8084/api/v1/<query>) and copies the JSON it answers
 * with into `answer`.
 *
 * `update` downloads from the internet, so this can block for a couple of
 * minutes; never call it from a thread that has to stay responsive.
 *
 * Returns the answer's length (0 if it was not JSON), or -1 if Payload
 * Manager is not running or stopped answering.
 */
int payload_manager_request(const char *method, const char *query,
                            char *answer, size_t capacity);
