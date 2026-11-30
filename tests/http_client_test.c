#include "check.h"
#include "http_client/http_date.h"

void test_http_client(void) {
  long long unix_ms = 0;

  CHECK(http_date_parse("Thu, 01 Jan 1970 00:00:00 GMT", &unix_ms));
  CHECK(unix_ms == 0);
  CHECK(http_date_parse(" Mon, 30 Nov 2026 12:36:29 GMT\r\nServer: x", &unix_ms));
  CHECK(unix_ms == 1796042189000LL);
  CHECK(http_date_parse("Thu, 29 Feb 2024 23:59:59 GMT", &unix_ms));
  CHECK(unix_ms == 1709251199000LL);

  CHECK(!http_date_parse("30 Nov 2026 12:36:29 GMT", &unix_ms)); /* no weekday */
  CHECK(!http_date_parse("Mon, 30 Foo 2026 12:36:29 GMT", &unix_ms));
  CHECK(!http_date_parse("Mon, 30 Nov 2026", &unix_ms));
  CHECK(!http_date_parse("", &unix_ms));
}
