#pragma once

/*
 * Token-skipping primitives shared by the JSON reader. Each returns the
 * position just past what it skipped, or NULL if the text ends first.
 */
const char *json_skip_whitespace(const char *cursor, const char *end);
const char *json_skip_string(const char *cursor, const char *end);
const char *json_skip_value(const char *cursor, const char *end);
