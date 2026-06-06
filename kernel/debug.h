#pragma once

#include <stdint.h>
#include <stddef.h>

#define ENABLE_LOGGING 1

#define QEMU 1


#define QEMU_STDOUT_PORT 0xe9

#if ENABLE_LOGGING
#define kernel_log(fmt, ...) do { \
    debug_log_printf(fmt __VA_OPT__(,) __VA_ARGS__); \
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

#define FOR_ALL_GP_REGS(DO) \
    DO(rax) \
    DO(rbx) \
    DO(rcx) \
    DO(rdx) \
    DO(rsi) \
    DO(rdi) \
    DO(rbp) \
    DO(rsp) \
    DO(r8) \
    DO(r9) \
    DO(r10) \
    DO(r11) \
    DO(r12) \
    DO(r13) \
    DO(r14) \
    DO(r15)

#define MOV_REG_TO_STRUCT_MEMBER(reg, ...) __asm__ volatile("mov %0, "#reg : "=m"(gp_regs.reg));
#define REG_FMT(reg, ...) "\n"#reg": %x"
#define REG_ARG(reg, ...) ,gp_regs->reg

#define DECLARE_STRUCT_MEMBER(reg, ...) size_t reg;
typedef struct {
    FOR_ALL_GP_REGS(DECLARE_STRUCT_MEMBER)
} gp_regs_t;

typedef struct stack_frame stack_frame_t;
struct stack_frame {
    stack_frame_t* next;
    size_t return_addr;
};

void debug_log_printf(const char* fmt, ...);
void debug_log_registers(gp_regs_t* gp_regs);
void debug_backtrace(gp_regs_t* gp_regs);
