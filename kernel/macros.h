#pragma once

#include "config.h"
#include "debug.h"

#define CONCAT_RAW(a, b) a##b
#define CONCAT(a, b) CONCAT_RAW(a, b)

#define STRINGIFY_RAW(x) #x
#define stringify(x) STRINGIFY_RAW(x)

#define ARG_SLIDE(_1, _2, _3, _4, _5, _6, _7, _8, _9, _10, N, ...) N
#define NARGS(...) ARG_SLIDE(__VA_ARGS__ __VA_OPT__(,) 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)
#define MACRO_DISPATCH(prefix, nargs) CONCAT(prefix, nargs)

#define likely(exp) __builtin_expect(!!(exp), 1)
#define unlikely(exp) __builtin_expect(!!(exp), 0)

#if !ENABLE_LOGGING
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
static inline void void_args(...) {return;}
#pragma GCC diagnostic pop
#endif

#if ENABLE_LOGGING
#define kernel_log(fmt, ...) debug_log_printf(fmt"\n" __VA_OPT__(,) __VA_ARGS__)
#else
#define kernel_log(...) void_args(__VA_ARGS__)
#endif

#define bsp_log(fmt, ...) do { \
    if (cpu_info->is_bsp) kernel_log(fmt __VA_OPT__(,) __VA_ARGS__); \
} while (0)

#define errorif(exp, action, fmt, ...) do { \
    if (unlikely(exp)) { \
        debug_log_printf(fmt"\n" __VA_OPT__(,) __VA_ARGS__); \
        do {action;} while (0); \
    } \
} while (0)

#define panicif(exp, fmt, ...) do { \
    if (unlikely(exp)) { \
        panic(fmt __VA_OPT__(,) __VA_ARGS__); \
    } \
} while (0)

#define pad_bytes(bytes) struct {uint8_t CONCAT(pad, __COUNTER__)[bytes];}; uint8_t:0

#define min(a, b) ({typeof(a) _a = (a); typeof(b) _b = (b); _a < _b ? _a : _b;})
#define max(a, b) ({typeof(a) _a = (a); typeof(b) _b = (b); _a > _b ? _a : _b;})

#define uint_div_ceil(n, d) ((n) == 0 ? 0 : 1 + (((n) - 1) / (d)))

#define align_up(n, pow2) ({typeof(n) _n = (n); typeof(pow2) _pow2 = (pow2); (_n + _pow2 - 1) & ~(_pow2-1);})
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

// TODO move this stuff to some spinlocks.h file or similar
typedef struct {
    volatile bool lock;
    size_t lapic_id;
} lock_t;

typedef struct {
    lock_t* lock;
    int memmodel;
} tl_lock_t;

// Stub for automatically releasing lock when returning out of thread_locked (...) block.
static inline void tl_cleanup(tl_lock_t* tl_lock) {
    __atomic_clear(&tl_lock->lock->lock, tl_lock->memmodel);
}

// Fourth argument controls whether to declare the lock i.e. if the lock is local to the invokation
#define THREAD_LOCKED_UNIQUE(id, memmodel, lock_name, ...) \
    CONCAT(outer, id): for (__VA_OPT__(static lock_t lock_name);;) \
        for (tl_lock_t __attribute__((cleanup(tl_cleanup))) CONCAT(lock_ptr, id) = {&lock_name, memmodel};;) \
            if (1) { \
                 if (lock_name.lapic_id != cpu_info->lapic_id) { \
                    spin_while (__atomic_test_and_set(&lock_name.lock, memmodel)); \
                    lock_name.lapic_id = cpu_info->lapic_id; \
                } \
                goto CONCAT(body, id); \
            } else while (1) \
                if (1) break CONCAT(outer, id); \
                else CONCAT(body, id):

#define THREAD_LOCKED_0(id) THREAD_LOCKED_UNIQUE(id, __ATOMIC_RELAXED, CONCAT(lock, id), declare)
#define THREAD_LOCKED_1(id, memmodel) THREAD_LOCKED_UNIQUE(id, memmodel, CONCAT(lock, id), declare)
#define THREAD_LOCKED_2(id, lock_name, memmodel) THREAD_LOCKED_UNIQUE(id, memmodel, lock_name)

// thread_locked (...) {
//     ...
// }
#define thread_locked(...) MACRO_DISPATCH(THREAD_LOCKED_, NARGS(__VA_ARGS__))(__COUNTER__, __VA_ARGS__)

// Won't work if stack is changed by timed code
#define TIME_UNIQUE(conversion, id) \
    CONCAT(outer, id): for (size_t CONCAT(start, id), CONCAT(end, id);;) \
        if (1) { \
            CONCAT(start, id) = rdtsc(); \
            goto CONCAT(body, id); \
        } else while (1) \
            if (1) { \
                CONCAT(end, id) = rdtsc(); \
                debug_log_printf("%d\n", conversion(CONCAT(end, id) - CONCAT(start, id))); \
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
                CONCAT(timeout_TSC, id) = rdtsc() + conversion(timeout); \
                goto CONCAT(conds, id); \
            } else CONCAT(timed_out, id): \
                if (0) \
                    spin_while (1) \
                        if (1) CONCAT(conds, id): { \
                            if (rdtsc() >= CONCAT(timeout_TSC, id)) goto CONCAT(timed_out, id); \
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

#define spin_timeout_ms(timeout_ms) spin_while_timeout_ms(true, timeout_ms)
#define spin_timeout_us(timeout_us) spin_while_timeout_us(true, timeout_us)
#define spin_timeout_ns(timeout_ns) spin_while_timeout_ns(true, timeout_ns)
#define spin_timeout_cycles(timeout_cycles) spin_while_timeout_cycles(true, timeout_cycles)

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
    debug_log_printf(fmt"\n" __VA_OPT__(,) __VA_ARGS__); \
    action; \
} while (0)
