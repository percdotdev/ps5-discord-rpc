#pragma once

/* Milliseconds from a clock that never jumps; for measuring intervals. */
long long clock_monotonic_ms(void);

/* Milliseconds since the Unix epoch; for timestamps shown to people. */
long long clock_unix_ms(void);

/* Sleeps for the given duration. */
void clock_sleep_ms(long long duration_ms);
