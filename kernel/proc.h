#pragma once

#include <stddef.h>
#include <stdint.h>

#include "debug.h"

#include "../arch/x86/vmm.h"

#define SAVE_GP_REG_STATE(reg, ...) __asm__ volatile("mov %0, " #reg : "=m"(pcb->gp_regs.reg));
#define SAVE_AVX2_REG_STATE(reg, ...) __asm__ volatile("vmovdqa ymmword ptr %0, " #reg : "=m"(pcb->avx2_regs.reg));

#define LOAD_GP_REG_STATE(reg, ...) __asm__ volatile("mov " #reg ", %0" :: "m"(pcb->gp_regs.reg));
#define LOAD_AVX2_REG_STATE(reg, ...) __asm__ volatile("vmovdqa " #reg ", ymmword ptr %0" :: "m"(pcb->avx2_regs.reg));

typedef struct pcb pcb_t;
struct __attribute__((aligned(32))) pcb {
    size_t pid;
    pcb_t* next;
    pcb_t* parent;

    gp_regs_t gp_regs;
    avx2_regs_t avx2_regs;
    size_t rflags;

    pt_entry_t* pml4t;

    void* proc_stack;
};

void proc_load_state(pcb_t* pcb);
void proc_save_state(pcb_t* pcb);
