#include <stdint.h>

#define ENABLE_LOGGING 1

#define DEBUG 0

#define QEMU 1
#define QEMU_STDOUT_PORT 0xe9

#define VGA_VRAM ((uint16_t*)0xffffffff800b8000)
#define VGA_VRAM_END ((uint16_t*)0xffffffff800b8f9e)

#define VGA_COLS 80
#define VGA_ROWS 25
#define VGA_COLOUR 0x07

#define VGA_INDEX_PORT 0x3d4
#define VGA_DATA_PORT 0x3d5

#define VGA_CURSOR_POS_LOW 0xf
#define VGA_CURSOR_POS_HIGH 0xe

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
void vga_update_cursor(int x, int y);
void vga_clear();
void vga_scroll();
void vga_newline();
void vga_putc_at_pos(char chr, int x, int y);
void vga_puts(char* str);

void lprintf(const char* fmt, ...);
