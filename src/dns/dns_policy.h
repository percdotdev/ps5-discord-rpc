#pragma once

/* How a connection may find the address of the host it is going to. */
typedef enum {
  /* Only the DNS server the console is configured to use. */
  DNS_SYSTEM_ONLY = 0,
  /* If that server blocks or does not know the host, ask a public one. */
  DNS_PUBLIC_FALLBACK,
} dns_policy;
