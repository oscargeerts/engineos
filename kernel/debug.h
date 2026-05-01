#pragma once

#include <stdint.h>

#define ENABLE_LOGGING 1

#define QEMU 1


#define QEMU_STDOUT_PORT 0xe9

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

void lprintf(const char* fmt, ...);
