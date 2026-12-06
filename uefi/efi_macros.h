#pragma once

#include "../kernel/macros.h"

#undef unreachable
#define unreachable __builtin_unreachable

#if ENABLE_LOGGING
#define uefi_log(fmt, ...) ulprintf(fmt __VA_OPT__(,) __VA_ARGS__)
#else
#define uefi_log(...) void_args(__VA_ARGS__)
#endif

#undef panicif
#define panicif(exp, fmt, ...) do { \
    if (unlikely(exp)) { \
        uefi_log(fmt __VA_OPT__(,) __VA_ARGS__); \
        bootloader_log_flush(); \
        uputs("Fatal error in UEFI bootloader."); \
        for(;;); \
    } \
} while (0)

#undef TIME_UNIQUE
#define TIME_UNIQUE(conversion, id) \
    CONCAT(outer, id): for (static size_t CONCAT(start, id), CONCAT(end, id);;) \
        if (1) { \
            CONCAT(start, id) = rdtsc(); \
            goto CONCAT(body, id); \
        } else while (1) \
            if (1) { \
                CONCAT(end, id) = rdtsc(); \
                ulprintf("%d", conversion(CONCAT(end, id) - CONCAT(start, id))); \
                break CONCAT(outer, id); \
            } else CONCAT(body, id):
