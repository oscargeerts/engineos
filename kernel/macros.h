#pragma once

#include "debug.h"

#define CONCAT(a, b) a##b

#define ARG_SLIDE(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, N, ...) N
#define NARGS(...) ARG_SLIDE(__VA_ARGS__ __VA_OPT__(,) 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)
#define MACRO_DISPATCH(prefix, nargs) CONCAT(prefix, nargs)

#define likely(exp) __builtin_expect(!!(exp), 1)
#define unlikely(exp) __builtin_expect(!!(exp), 0)

#if !ENABLE_LOGGING
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
static inline void __void_args(const char* format, ...) {return;}
#pragma GCC diagnostic pop
#endif

#if ENABLE_LOGGING
#define kernel_log(fmt, ...) debug_log_printf(fmt __VA_OPT__(,) __VA_ARGS__)
#else
#define kernel_log(fmt, ...) __void_args(fmt __VA_OPT__(,) __VA_ARGS__)
#endif

#define bsp_log(fmt, ...) do { \
    if (cpu_info.is_bsp) kernel_log(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0);

#define errorif(exp, action, fmt, ...) do { \
    if (unlikely(exp)) { \
        debug_log_printf(fmt __VA_OPT__(,) __VA_ARGS__); \
        do {action;} while (0); \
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

#define uint_div_ceil(n, d) ((n) == 0 ? 0 : 1 + (((n) - 1) / (d)))

#define align_up(n, pow2) ({typeof(n) _n = (n); typeof(pow2) _pow2 = (pow2); ((_n) & ~(_pow2-1)) + _pow2;})
#define align_down(n, pow2) ({typeof(n) _n = (n); typeof(pow2) _pow2 = (pow2); (_n) & ~(_pow2-1);})

#define num_pages(bytes) uint_div_ceil(bytes, PAGE_SIZE_4KB)
#define num_frames(bytes) uint_div_ceil(bytes, FRAME_SIZE)
#define num_sectors(bytes) uint_div_ceil(bytes, NVME_SECTOR_SIZE)

#define convert_ptr_to_user(ptr) (ptr - VMM_KERNEL_BASE_ADDR + USER_PHYS_MAP_BASE)

#define SPIN_WHILE_UNIQUE(cond, id) \
    while (cond) \
        if (1) { \
            pause(); \
            goto CONCAT(body, id); \
        } else CONCAT(body, id):

// spin_while (...) {
//     ...
// }
#define spin_while(cond) SPIN_WHILE_UNIQUE(cond, __COUNTER__)

// Stubs for automatically releasing lock when returning out of thread_locked (...) block.  Surely there's a prettier way.
#define LOCK_CLEANUP(memorder) \
static inline void CONCAT(tl_cleanup, memorder)(volatile bool** lock_ptr_addr) { \
    __atomic_clear(*lock_ptr_addr, memorder); \
} _Static_assert(1)

LOCK_CLEANUP(__ATOMIC_RELAXED);
LOCK_CLEANUP(__ATOMIC_ACQUIRE);
LOCK_CLEANUP(__ATOMIC_RELEASE);
LOCK_CLEANUP(__ATOMIC_SEQ_CST);

// Fourth argument controls whether to declare the lock i.e. if the lock is local to the invokation
#define THREAD_LOCKED_UNIQUE(id, memorder, lock, ...) \
    CONCAT(outer, id): for (__VA_OPT__(static volatile bool lock = 0);;) \
        for (volatile bool* __attribute__((cleanup(CONCAT(tl_cleanup, memorder)))) CONCAT(lock_ptr, id) = &lock;;) \
            if (1) { \
                spin_while (__atomic_test_and_set(&lock, memorder)); \
                goto CONCAT(body, id); \
            } else while (1) \
                if (1) break CONCAT(outer, id); \
                else CONCAT(body, id):

#define THREAD_LOCKED_0() THREAD_LOCKED_UNIQUE(__COUNTER__, __ATOMIC_RELAXED, CONCAT(lock, id), declare)
#define THREAD_LOCKED_1(memorder) THREAD_LOCKED_UNIQUE(__COUNTER__, memorder, CONCAT(lock, id), declare)
#define THREAD_LOCKED_2(lock_name, memorder) THREAD_LOCKED_UNIQUE(__COUNTER__, memorder, lock_name)

// thread_locked (...) {
//     ...
// }
#define thread_locked(...) MACRO_DISPATCH(THREAD_LOCKED_, NARGS(__VA_ARGS__))(__VA_ARGS__)

// 'startID' and 'endID' must be static in case stack is switched during timing
#define TIME_UNIQUE(conversion, id) \
    CONCAT(outer, id): for (static thread_local size_t CONCAT(start, id), CONCAT(end, id);;) \
        if (1) { \
            CONCAT(start, id) = TSC_read(); \
            goto CONCAT(body, id); \
        } else while (1) \
            if (1) { \
                CONCAT(end, id) = TSC_read(); \
                debug_log_printf("%d", conversion(CONCAT(end, id) - CONCAT(start, id))); \
                break CONCAT(outer, id); \
            } else CONCAT(body, id):

// time_* {
//     ...
// }
#define time_ms TIME_UNIQUE(cycles_to_ms, __COUNTER__)
#define time_us TIME_UNIQUE(cycles_to_us, __COUNTER__)
#define time_ns TIME_UNIQUE(cycles_to_ns, __COUNTER__)
#define time_cycles TIME_UNIQUE(, __COUNTER__)

#define SPIN_WHILE_TIMEOUT_UNIQUE(cond, timeout, conversion, id) \
    if (likely(cond)) \
        CONCAT(outer, id): for (size_t CONCAT(timeout_TSC, id), CONCAT(i, id) = 0; CONCAT(i, id)++ < 1;) \
            if (1) { \
                CONCAT(timeout_TSC, id) = TSC_read() + conversion(timeout); \
                goto CONCAT(conds, id); \
            } else CONCAT(timed_out, id): \
                if (0) \
                    spin_while (1) \
                        if (1) CONCAT(conds, id): { \
                            if (TSC_read() >= CONCAT(timeout_TSC, id)) goto CONCAT(timed_out, id); \
                            if (!(cond)) break CONCAT(outer, id); \
                            goto CONCAT(body, id); \
                        } else CONCAT(body, id):

// spin_while_timeout_* (...) {
//     ...
// }
#define spin_while_timeout_ms(cond, timeout_ms) SPIN_WHILE_TIMEOUT_UNIQUE(cond, timeout_ms, ms_to_cycles, __COUNTER__)
#define spin_while_timeout_us(cond, timeout_us) SPIN_WHILE_TIMEOUT_UNIQUE(cond, timeout_us, us_to_cycles, __COUNTER__)
#define spin_while_timeout_ns(cond, timeout_ns) SPIN_WHILE_TIMEOUT_UNIQUE(cond, timeout_ns, ns_to_cycles, __COUNTER__)
#define spin_while_timeout_cycles(cond, timeout_cycles) SPIN_WHILE_TIMEOUT_UNIQUE(cond, timeout_cycles, , __COUNTER__)

// spin_while_timeout_* (...) {
//     ...
// } if_timeout {
//     ...
// }
#define if_timeout else

// spin_while_timeout_* (...) {
//     ...
// } error_if_timeout(...);
#define error_if_timeout(action, fmt, ...) else do { \
    debug_log_printf(fmt __VA_OPT__(,) __VA_ARGS__); \
    action; \
} while (0)
