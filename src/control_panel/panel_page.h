#pragma once

#include <stddef.h>

/* The panel's single HTML page (panel_page.html), embedded in the binary. */
extern const char panel_page[];

size_t panel_page_size(void);
