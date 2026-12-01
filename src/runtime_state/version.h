#pragma once

/* The release workflow passes the real version to the compiler
 * (make DAEMON_VERSION=x.y.z); any other build calls itself "dev". */
#ifndef DAEMON_VERSION
#define DAEMON_VERSION "dev"
#endif
