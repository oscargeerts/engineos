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

#define log_reg(reg, remaining) debug_log_printf(#reg": %x\n", gp_regs->reg); remaining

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

typedef union {
    uint64_t raw;
    struct {
        uint64_t rpl:2;
        uint64_t ti:1;
        uint64_t index:13;
        uint64_t:48;
    };
} segment_selector_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t pe:1;
        uint64_t mp:1;
        uint64_t em:1;
        uint64_t ts:1;
        uint64_t et:1;
        uint64_t ne:1;
        uint64_t:10;
        uint64_t wp:1;
        uint64_t:1;
        uint64_t am:1;
        uint64_t:10;
        uint64_t nw:1;
        uint64_t cd:1;
        uint64_t pg:1;
        uint64_t:32;
    };
} cr0_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t vme:1;
        uint64_t pvi:1;
        uint64_t tsd:1;
        uint64_t de:1;
        uint64_t pse:1;
        uint64_t pae:1;
        uint64_t mce:1;
        uint64_t pge:1;
        uint64_t pce:1;
        uint64_t osfxsr:1;
        uint64_t osxmmexcpt:1;
        uint64_t ump:1;
        uint64_t la57:1;
        uint64_t vmxe:1;
        uint64_t smxe:1;
        uint64_t:1;
        uint64_t fsgsbase:1;
        uint64_t pcide:1;
        uint64_t osxsave:1;
        uint64_t:1;
        uint64_t smep:1;
        uint64_t smap:1;
        uint64_t pke:1;
        uint64_t cet:1;
        uint64_t pks:1;
        uint64_t:39;
    };
} cr4_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t priority:4;
        uint64_t:60;
    };
} cr8_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t x87:1;
        uint64_t sse:1;
        uint64_t avx:1;
        uint64_t bndreg:1;
        uint64_t bndcsr:1;
        uint64_t opmask:1;
        uint64_t zmm_hi256:1;
        uint64_t hi16_zmm:1;
        uint64_t:1;
        uint64_t pkru:1;
        uint64_t:54;
    };
} xcr0_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t sce:1;
        uint64_t:7;
        uint64_t lme:1;
        uint64_t:1;
        uint64_t lma:1;
        uint64_t nxe:1;
        uint64_t svme:1;
        uint64_t lmsle:1;
        uint64_t ffxsr:1;
        uint64_t tce:1;
        uint64_t:48;
    };
} efer_t;

typedef struct {
    for_all_gp_regs(declare_gp_regs_struct_member);

    uint64_t rip;

    segment_selector_t cs;
    uint64_t:48;

    rflags_t rflags;

    segment_selector_t ss;
    uint64_t:48;
} isr_frame_t;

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

typedef uint64_t ymm_t __attribute__((vector_size(32)));
#define declare_avx2_regs_struct_member(reg, ...) ymm_t reg;
typedef struct __attribute__((aligned(32))) {
    for_all_avx2_regs(declare_avx2_regs_struct_member);
} avx2_regs_t;
