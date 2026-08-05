#pragma once

#include <stddef.h>
#include <stdint.h>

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
