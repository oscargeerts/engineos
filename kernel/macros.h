#pragma once

#define likely(exp) __builtin_expect(!!(exp), 1)
#define unlikely(exp) __builtin_expect(!!(exp), 0)

#define errorif(exp, ret, fmt, ...) do { \
    if (unlikely(!!(exp))) { \
        kernel_log(fmt __VA_OPT__(,) __VA_ARGS__); \
        return ret; \
    } \
} while (0)

#define panicif(exp, fmt, ...) do { \
    if (unlikely(exp)) { \
        panic(fmt __VA_OPT__(,) __VA_ARGS__); \
    } \
} while (0)

#define pad_bytes(bytes) _BitInt(bytes*8):(bytes*8)

#define CONCAT(a, b) a##b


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
