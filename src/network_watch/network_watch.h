#pragma once

#include <stdbool.h>

/*
 * Watches the console's network on its own thread, the way PS5 Payload
 * Manager does: the LAN address is checked every few seconds, and waking
 * from Rest Mode is noticed both by SIGCONT and by the clocks jumping.
 *
 * Whenever the address appears, changes or vanishes, or the console wakes
 * up, the generation goes up. Connections opened before that are presumed
 * dead: the control panel re-opens its port and the Discord link
 * reconnects at once instead of waiting out its back-off.
 */
void network_watch_start(void);

/* Goes up by one on every change described above. */
unsigned network_watch_generation(void);

/*
 * False only while the console is known to have no LAN address. If the
 * address cannot be read at all, the network is assumed to be up.
 */
bool network_watch_is_up(void);
