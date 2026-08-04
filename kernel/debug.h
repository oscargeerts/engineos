#pragma once

#include <stdint.h>
#include <stddef.h>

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

#define SINGLE_THREADED_UNIQUE(memorder, id) \
    static volatile bool CONCAT(lock, id) = 0; \
    spin_while(__atomic_test_and_set(&CONCAT(lock, id), memorder)); \
    goto CONCAT(body, id); \
    while (1) \
        if (1) {__atomic_clear(&CONCAT(lock, id), memorder); break;} \
        else CONCAT(body, id):

#define single_threaded(memorder) SINGLE_THREADED_UNIQUE(memorder, __COUNTER__)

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

#define FOR_ALL_AVX2_REGS(DO) \
    DO(ymm0) \
    DO(ymm1) \
    DO(ymm2) \
    DO(ymm3) \
    DO(ymm4) \
    DO(ymm5) \
    DO(ymm6) \
    DO(ymm7) \
    DO(ymm8) \
    DO(ymm9) \
    DO(ymm10) \
    DO(ymm11) \
    DO(ymm12) \
    DO(ymm13) \
    DO(ymm14) \
    DO(ymm15)

#define MOV_GP_REG_TO_STRUCT_MEMBER(reg, ...) __asm__ volatile("mov %0, "#reg : "=m"(gp_regs.reg));
#define GP_REG_FMT(reg, ...) "\n"#reg": %x"
#define GP_REG_ARG(reg, ...) ,gp_regs->reg

#define DECLARE_GP_REGS_STRUCT_MEMBER(reg, ...) uint64_t reg;
typedef struct {
    FOR_ALL_GP_REGS(DECLARE_GP_REGS_STRUCT_MEMBER)
} gp_regs_t;

typedef size_t ymm_t __attribute__((vector_size(32)));
#define DECLARE_AVX2_REGS_STRUCT_MEMBER(reg, ...) ymm_t reg;
typedef struct __attribute__((aligned(32))) {
    FOR_ALL_AVX2_REGS(DECLARE_AVX2_REGS_STRUCT_MEMBER)
} avx2_regs_t;

typedef struct stack_frame stack_frame_t;
struct stack_frame {
    stack_frame_t* next;
    size_t return_addr;
};

void debug_log_printf(const char* fmt, ...);
void debug_log_registers(gp_regs_t* gp_regs);
void debug_backtrace(gp_regs_t* gp_regs);
