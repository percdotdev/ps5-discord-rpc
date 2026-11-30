/*
 * Adjustments applied on top of the default Mbed TLS configuration
 * (passed to the library build via MBEDTLS_USER_CONFIG_FILE).
 *
 * The PS5 has no /dev/urandom-style source that Mbed TLS knows about, so
 * entropy comes from tls_entropy.c. The daemon drives its own sockets, so
 * the library's socket and timing helpers are left out.
 */
#define MBEDTLS_NO_PLATFORM_ENTROPY
#define MBEDTLS_ENTROPY_HARDWARE_ALT

#undef MBEDTLS_NET_C
#undef MBEDTLS_TIMING_C
