#pragma once

#include <stdbool.h>

/*
 * Parses the value of an HTTP Date header, such as
 * "Mon, 30 Nov 2026 12:36:29 GMT", into Unix time in milliseconds.
 */
bool http_date_parse(const char *text, long long *unix_ms);
