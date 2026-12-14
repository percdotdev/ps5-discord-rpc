#include "network_watch/network_address.h"

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/socket.h>

/* An interface still being set up reports 0.0.0.0, which is no address. */
static bool is_lan_address(const struct ifaddrs *entry) {
  if (!entry->ifa_addr || entry->ifa_addr->sa_family != AF_INET ||
      (entry->ifa_flags & IFF_LOOPBACK) || !(entry->ifa_flags & IFF_UP)) {
    return false;
  }
  const struct sockaddr_in *ipv4 = (const struct sockaddr_in *)entry->ifa_addr;
  return ipv4->sin_addr.s_addr != htonl(INADDR_ANY) &&
         ipv4->sin_addr.s_addr != htonl(INADDR_LOOPBACK);
}

bool network_address_read(char address[NETWORK_ADDRESS_SIZE]) {
  struct ifaddrs *entries;
  address[0] = '\0';

  if (getifaddrs(&entries) != 0) {
    return false;
  }
  for (struct ifaddrs *entry = entries; entry; entry = entry->ifa_next) {
    if (is_lan_address(entry)) {
      const struct sockaddr_in *ipv4 =
          (const struct sockaddr_in *)entry->ifa_addr;
      if (inet_ntop(AF_INET, &ipv4->sin_addr, address,
                    NETWORK_ADDRESS_SIZE) == NULL) {
        address[0] = '\0';
      }
      break;
    }
  }
  freeifaddrs(entries);
  return true;
}
