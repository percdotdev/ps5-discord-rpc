#pragma once

#include <stdbool.h>

#define NETWORK_ADDRESS_SIZE 16 /* "255.255.255.255" and its terminator */

/*
 * Reads the console's LAN address, e.g. "192.168.1.50", or "" while it has
 * none (cable out, Wi-Fi gone, still waking from Rest Mode). Returns false
 * if the system could not be asked at all; the address is then unknown.
 */
bool network_address_read(char address[NETWORK_ADDRESS_SIZE]);
