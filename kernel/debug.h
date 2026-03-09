#include <stdint.h>

#define ENABLE_LOGGING 1

#define DEBUG 1

#define QEMU 1
#define QEMU_STDOUT_PORT 0xe9

#define VGA_COLS 80
#define VGA_ROWS 25
#define VGA_COLOUR 0x07

#define VGA_VRAM_END ((uint16_t*)0xb8f9e)

#if ENABLE_LOGGING
#define kernel_log(fmt, ...) do { \
    lprintf(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)
#else
#define kernel_log(fmt, ...)
#endif

#define errorif(exp, fmt, ...) do { \
    if (!!(exp)) { \
        kernel_log(fmt __VA_OPT__(,) __VA_ARGS__); \
        return -1; \
    } \
} while (0)

void vga_set_position(uint8_t x, uint8_t y);
void vga_clear();
void vga_scroll();
void vga_newline();
void vga_putc_at_pos(char chr, int x, int y);
void vga_puts(char* str);

void lprintf(const char* fmt, ...);
