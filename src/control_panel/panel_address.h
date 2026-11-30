#pragma once

#include <stdbool.h>
#include <stddef.h>

/*
 * Works out the address people should type into a browser to reach the
 * panel, e.g. "http://192.168.1.50:9480". Returns false if the console
 * has no network address yet.
 */
bool panel_address_describe(int port, char *url, size_t capacity);
