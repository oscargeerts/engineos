#pragma once

#include <stddef.h>
#include <stdint.h>

#define XSAVES_ALIGN 0x40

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

#define PUSH_GP_REGS __asm__ volatile ( \
        "push rax;" \
        "push rbx;" \
        "push rcx;" \
        "push rdx;" \
        "push rsi;" \
        "push rdi;" \
        "push r8;" \
        "push r9;" \
        "push r10;" \
        "push r11;" \
        "push r12;" \
        "push r13;" \
        "push r14;" \
        "push r15;" \
        "pushf" \
)

#define POP_GP_REGS __asm__ volatile ( \
        "popf;" \
        "pop r15;" \
        "pop r14;" \
        "pop r13;" \
        "pop r12;" \
        "pop r11;" \
        "pop r10;" \
        "pop r9;" \
        "pop r8;" \
        "pop rdi;" \
        "pop rsi;" \
        "pop rdx;" \
        "pop rcx;" \
        "pop rbx;" \
        "pop rax;" \
)

#define DECLARE_GP_REGS_STRUCT_MEMBER(reg, ...) uint64_t reg;
typedef struct {
    FOR_ALL_GP_REGS(DECLARE_GP_REGS_STRUCT_MEMBER)
} gp_regs_t;

typedef size_t ymm_t __attribute__((vector_size(32)));
#define DECLARE_AVX2_REGS_STRUCT_MEMBER(reg, ...) ymm_t reg;
typedef struct __attribute__((aligned(32))) {
    FOR_ALL_AVX2_REGS(DECLARE_AVX2_REGS_STRUCT_MEMBER)
} avx2_regs_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t cf:1;
        uint64_t:1;
        uint64_t pf:1;
        uint64_t:1;
        uint64_t af:1;
        uint64_t:1;
        uint64_t zf:1;
        uint64_t sf:1;
        uint64_t tf:1;
        uint64_t ie:1;
        uint64_t df:1;
        uint64_t of:1;
        uint64_t iopl:2;
        uint64_t nt:1;
        uint64_t:1;
        uint64_t rf:1;
        uint64_t vm:1;
        uint64_t ac:1;
        uint64_t vif:1;
        uint64_t vip:1;
        uint64_t id:1;
        uint64_t:42;
    };
} rflags_t;
