#include "control_panel/panel_page.h"

/*
 * Embeds panel_page.html as-is. The assembler looks the file up on the
 * include path, so the build must pass -Isrc.
 */
__asm__(".section .rodata\n"
        ".global panel_page\n"
        "panel_page:\n"
        ".incbin \"control_panel/panel_page.html\"\n"
        ".global panel_page_end\n"
        "panel_page_end:\n"
        ".byte 0\n"
        ".text\n");

extern const char panel_page_end[];

size_t panel_page_size(void) {
  return (size_t)(panel_page_end - panel_page);
}
