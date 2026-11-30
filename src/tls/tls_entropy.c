/*
 * Entropy source for Mbed TLS (enabled by MBEDTLS_ENTROPY_HARDWARE_ALT).
 * The library calls this by name; it has no header of its own.
 */
#include <stddef.h>
#include <stdlib.h>

int mbedtls_hardware_poll(void *context, unsigned char *output, size_t length,
                          size_t *written) {
  (void)context;
  arc4random_buf(output, length);
  *written = length;
  return 0;
}
