#pragma once

#include <stddef.h>
#include <stdint.h>

#define XSAVES_ALIGN 0x40

#define for_all_gp_regs(DO) \
    DO(rax, \
    DO(rbx, \
    DO(rcx, \
    DO(rdx, \
    DO(rsi, \
    DO(rdi, \
    DO(rbp, \
    DO(rsp, \
    DO(r8, \
    DO(r9, \
    DO(r10, \
    DO(r11, \
    DO(r12, \
    DO(r13, \
    DO(r14, \
    DO(r15, \
))))))))))))))))

#define for_all_callee_saved_regs(DO) \
    DO(rbx, \
    DO(rbp, \
    DO(r12, \
    DO(r13, \
    DO(r14, \
    DO(r15, \
))))))

#define push_gp_reg(reg, remaining) __asm__ volatile("push "#reg); remaining
#define pop_gp_reg(reg, remaining) remaining __asm__ volatile("pop "#reg);

#define mov_gp_reg_to_struct_member(reg, remaining) __asm__ volatile("mov %0, "#reg : "=m"(gp_regs.reg)); remaining

#define gp_reg_fmt(reg, remaining) "\n"#reg": %x" remaining
#define gp_reg_arg(reg, remaining) ,gp_regs->reg remaining

#define declare_gp_regs_struct_member(reg, remaining) uint64_t reg; remaining
typedef struct {
    for_all_gp_regs(declare_gp_regs_struct_member)
} gp_regs_t;

#define push_flags() __asm__ volatile("pushf")
#define pop_flags() __asm__ volatile("popf")

typedef union {
    uint64_t raw;
    struct {
        uint64_t cf:1;
        uint64_t always_1:1;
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

#define for_all_avx2_regs(DO) \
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

typedef size_t ymm_t __attribute__((vector_size(32)));
#define declare_avx2_regs_struct_member(reg, ...) ymm_t reg;
typedef struct __attribute__((aligned(32))) {
    for_all_avx2_regs(declare_avx2_regs_struct_member);
} avx2_regs_t;
