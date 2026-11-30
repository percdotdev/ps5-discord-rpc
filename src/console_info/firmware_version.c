#include "console_info/firmware_version.h"

#include <stdio.h>

#include <ps5/kernel.h>

void firmware_version_describe(char text[FIRMWARE_VERSION_SIZE]) {
  firmware_version_format(kernel_get_fw_version(), text);
}
