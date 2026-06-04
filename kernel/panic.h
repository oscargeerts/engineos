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

#define DECLARE_STRUCT_MEMBER(reg, ...) size_t reg;
typedef struct {
    FOR_ALL_GP_REGS(DECLARE_STRUCT_MEMBER)
} gp_regs_t;

__attribute__((noreturn)) void panic(const char* msg);
