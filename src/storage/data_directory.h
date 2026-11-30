#pragma once

/* Overridable so the daemon can be exercised off-console. */
#ifndef DATA_DIRECTORY
#define DATA_DIRECTORY "/data/ps5-discord-rpc"
#endif

/* Creates the daemon's data directory if it is missing. Returns 0 on success. */
int data_directory_ensure(void);
