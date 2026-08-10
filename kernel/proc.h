#pragma once

#include <stddef.h>
#include <stdint.h>

#include "debug.h"

#include "../arch/x86/vmm.h"

#define MSR_GS_BASE 0xc0000101
#define MSR_KERNEL_GS_BASE 0xc0000102

#define USER_PHYS_MAP_BASE 0x400000000000ul

#define PROC_CODE_BASE ((void*)0x200000)
#define PROC_STACK_BASE ((void*)0x7fc00000)

#define SAVE_GP_REG_STATE(reg, ...) __asm__ volatile("mov %0, " #reg : "=m"(curr_proc->gp_regs.reg));
#define LOAD_GP_REG_STATE(reg, ...) __asm__ volatile("mov " #reg ", %0" :: "m"(curr_proc->gp_regs.reg));

#define SAVE_AVX2_REG_STATE(reg, ...) __asm__ volatile("vmovdqa ymmword ptr %0, " #reg : "=m"(curr_proc->avx2_regs.reg));
#define LOAD_AVX2_REG_STATE(reg, ...) __asm__ volatile("vmovdqa " #reg ", ymmword ptr %0" :: "m"(curr_proc->avx2_regs.reg));

typedef size_t pid_t;

typedef struct {
    paddr_t base;
    size_t n;
} proc_frame_allocation_t;

typedef struct pcb pcb_t;
struct __attribute__((aligned(32))) pcb {
    void* kernel_rsp;
    void* user_rsp;

    pid_t pid;
    pcb_t* next;
    pcb_t* parent;

    gp_regs_t gp_regs;
    avx2_regs_t avx2_regs;
    size_t rflags;

    pt_entry_t* pml4t;

    void* proc_code;
    size_t proc_code_size;

    void* proc_stack;
    size_t proc_stack_size;

    void* proc_kernel_stack;
    size_t proc_kernel_stack_size;

    proc_frame_allocation_t* proc_allocations;
    size_t proc_allocations_size;
    size_t proc_num_allocated_frames;
};

extern pcb_t* curr_proc;

size_t proc_exec(const char* path, int argc, char** argv);
size_t proc_exit(size_t code);
