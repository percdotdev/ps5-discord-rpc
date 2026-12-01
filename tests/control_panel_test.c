#include "check.h"
#include "control_panel/panel_query.h"

void test_control_panel(void) {
  char value[16];

  CHECK(panel_query_read("q=elden+ring", "q", value, sizeof(value)));
  CHECK_TEXT(value, "elden ring");
  CHECK(panel_query_read("page=2&q=god%20of%20war&x=1", "q", value,
                         sizeof(value)));
  CHECK_TEXT(value, "god of war");
  CHECK(panel_query_read("q=Pok%C3%A9mon", "q", value, sizeof(value)));
  CHECK_TEXT(value, "Pok\xC3\xA9mon");
  CHECK(panel_query_read("q=50%25%zz", "q", value, sizeof(value)));
  CHECK_TEXT(value, "50%%zz");

  /* A longer value is cut to fit. */
  CHECK(panel_query_read("q=abcdefghijklmnopqrstuvwxyz", "q", value,
                         sizeof(value)));
  CHECK_TEXT(value, "abcdefghijklmno");

  CHECK(!panel_query_read("query=1&qq=2", "q", value, sizeof(value)));
  CHECK_TEXT(value, "");
  CHECK(!panel_query_read("", "q", value, sizeof(value)));
}
