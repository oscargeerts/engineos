#pragma once

#include "debug.h"

#define CONCAT(a, b) a##b

#define likely(exp) __builtin_expect(!!(exp), 1)
#define unlikely(exp) __builtin_expect(!!(exp), 0)

#if !ENABLE_LOGGING
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
static inline void __void_args(const char* format, ...) {return;}
#pragma GCC diagnostic pop
#endif

#if ENABLE_LOGGING
#define kernel_log(fmt, ...) do { \
    debug_log_printf(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)
#else
#define kernel_log(fmt, ...) do { \
    __void_args(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)
#endif

#define errorif(exp, ret, fmt, ...) do { \
    if (unlikely(exp)) { \
        debug_log_printf(fmt __VA_OPT__(,) __VA_ARGS__); \
        return ret; \
    } \
} while (0)

#define panicif(exp, fmt, ...) do { \
    if (unlikely(exp)) { \
        panic(fmt __VA_OPT__(,) __VA_ARGS__); \
    } \
} while (0)

#define pad_bytes(bytes) _BitInt(bytes*8):(bytes*8)

#define min(a, b) ({typeof(a) _a = (a); typeof(b) _b = (b); _a < _b ? _a : _b;})
#define max(a, b) ({typeof(a) _a = (a); typeof(b) _b = (b); _a > _b ? _a : _b;})

#define SPIN_WHILE_TIMEOUT_UNIQUE(cond, timeout_ms, id) do { \
    size_t CONCAT(start, id) = system_clock_ms(), CONCAT(_cond, id); \
    spin_while((CONCAT(_cond, id) = (cond)) && (system_clock_ms() - CONCAT(start, id) < timeout_ms)); \
    if (CONCAT(_cond, id)) debug_log_printf("Error: \""#cond "\" timed out after %d ms (%s:%d %s())", timeout_ms, __FILE__, __LINE__, __func__); \
} while (0)

#define spin_while_timeout(cond, timeout_ms) SPIN_WHILE_TIMEOUT_UNIQUE(cond, timeout_ms, __COUNTER__)

#define THREAD_LOCKED_UNIQUE(memorder, id) \
    CONCAT(outer, id): for (static volatile bool CONCAT(lock, id) = 0;;) \
        if (1) { \
            spin_while(__atomic_test_and_set(&CONCAT(lock, id), memorder)); \
            goto CONCAT(body, id); \
        } else while (1) \
            if (1) { \
                __atomic_clear(&CONCAT(lock, id), memorder); \
                break CONCAT(outer, id); \
            } else CONCAT(body, id):

#define thread_locked(memorder) THREAD_LOCKED_UNIQUE(memorder, __COUNTER__)

#define TIME_UNIQUE(duration, id) \
    CONCAT(outer, id): for (static size_t CONCAT(start, id), CONCAT(end, id);;) \
        if (1) { \
            CONCAT(start, id) = TSC_read(); \
            goto CONCAT(body, id); \
        } \
        else while (1) \
            if (1) { \
                CONCAT(end, id) = TSC_read(); \
                debug_log_printf("%d", duration(CONCAT(end, id) - CONCAT(start, id))); \
                break CONCAT(outer, id); \
            } else CONCAT(body, id):

#define time_ms TIME_UNIQUE(duration_ms, __COUNTER__)
#define time_us TIME_UNIQUE(duration_us, __COUNTER__)
#define time_ns TIME_UNIQUE(duration_ns, __COUNTER__)
#define time_cycles TIME_UNIQUE(, __COUNTER__)
