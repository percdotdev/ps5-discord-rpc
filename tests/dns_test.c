#include "check.h"
#include "dns/dns_message.h"

static void test_query(void) {
  uint8_t message[DNS_MESSAGE_CAPACITY];
  static const uint8_t expected[] = {
      0x12, 0x34, 0x01, 0x00, 0, 1, 0, 0, 0, 0, 0, 0, /* header */
      2, 'a', 'b', 3, 'c', 'o', 'm', 0,               /* ab.com */
      0, 1, 0, 1,                                     /* A, IN */
  };

  size_t size =
      dns_message_write_query(message, sizeof(message), 0x1234, "ab.com");
  CHECK(size == sizeof(expected));
  CHECK(memcmp(message, expected, sizeof(expected)) == 0);

  CHECK(dns_message_write_query(message, sizeof(message), 1, "") == 0);
  CHECK(dns_message_write_query(message, sizeof(message), 1, "a..b") == 0);
  CHECK(dns_message_write_query(message, 16, 1, "example.com") == 0);
}

static void test_response(void) {
  /* ab.com -> CNAME cd.com -> A 93.184.216.34, names compressed. */
  uint8_t response[] = {
      0x12, 0x34, 0x81, 0x80, 0, 1, 0, 2, 0, 0, 0, 0,
      2, 'a', 'b', 3, 'c', 'o', 'm', 0, 0, 1, 0, 1,
      0xC0, 12, 0, 5, 0, 1, 0, 0, 0, 60, 0, 5, 2, 'c', 'd', 0xC0, 15,
      0xC0, 36, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, 93, 184, 216, 34,
  };
  uint8_t address[4] = {0};

  CHECK(dns_message_read_address(response, sizeof(response), 0x1234, address));
  CHECK(address[0] == 93 && address[1] == 184 && address[2] == 216 &&
        address[3] == 34);

  /* Wrong query ID, truncated data and error codes are all refused. */
  CHECK(!dns_message_read_address(response, sizeof(response), 0x9999, address));
  CHECK(!dns_message_read_address(response, sizeof(response) - 2, 0x1234,
                                  address));
  response[3] = 0x83; /* NXDOMAIN */
  CHECK(!dns_message_read_address(response, sizeof(response), 0x1234, address));
}

void test_dns(void) {
  test_query();
  test_response();
}
