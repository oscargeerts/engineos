#include <stdint.h>

#define DEBUG 1

#define QEMU 1
#define QEMU_STDOUT_PORT 0xe9

#define VGA_COLS 80
#define VGA_ROWS 25
#define VGA_COLOUR 0x07

#if DEBUG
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

uint16_t get_position();
void set_position(uint8_t x, uint8_t y);
void tscroll();
void tnewline();
int tputs(char* str);

void lprintf(const char* fmt, ...);
