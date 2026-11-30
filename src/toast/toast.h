#pragma once

/* Shows a native PS5 toast notification. */
void toast_show(const char *format, ...) __attribute__((format(printf, 1, 2)));
