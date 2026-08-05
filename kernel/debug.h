#pragma once

#include <stddef.h>

#include "../arch/x86/registers.h"

#define ENABLE_LOGGING 1

#define QEMU 1


#define QEMU_STDOUT_PORT 0xe9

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

typedef struct stack_frame stack_frame_t;
struct stack_frame {
    stack_frame_t* next;
    size_t return_addr;
};

void debug_log_printf(const char* fmt, ...);
void debug_log_registers(gp_regs_t* gp_regs);
void debug_backtrace(gp_regs_t* gp_regs);
