#pragma once

#include <stddef.h>

#define FIRMWARE_VERSION_SIZE 16

/* Writes the console's system software version, e.g. "13.60". */
void firmware_version_describe(char text[FIRMWARE_VERSION_SIZE]);

/* Formats the kernel's packed version number (0x13600000 is "13.60"). */
void firmware_version_format(unsigned int packed,
                             char text[FIRMWARE_VERSION_SIZE]);
