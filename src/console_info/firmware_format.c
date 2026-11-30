#include <stdio.h>

#include "console_info/firmware_version.h"

/*
 * The kernel packs the version as binary-coded decimal in the top two
 * bytes: major in the first, minor in the second.
 */
void firmware_version_format(unsigned int packed,
                             char text[FIRMWARE_VERSION_SIZE]) {
  unsigned int major = (packed >> 24) & 0xFF;
  unsigned int minor = (packed >> 16) & 0xFF;
  snprintf(text, FIRMWARE_VERSION_SIZE, "%x.%02x", major, minor);
}
