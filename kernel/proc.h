#pragma once

#include <stddef.h>
#include <stdint.h>

#include "debug.h"

#include "../arch/x86/vmm.h"

#define MSR_IA32_EFER 0xc0000080
#define MSR_IA32_STAR 0xc0000081
#define MSR_IA32_LSTAR 0xc0000082
#define MSR_IA32_CSTAR 0xc0000083
#define MSR_IA32_SFMASK 0xc0000084

#define MSR_GS_BASE 0xc0000101
#define MSR_KERNEL_GS_BASE 0xc0000102

#define USER_PHYS_MAP_BASE 0x400000000000ul

#define PROC_CODE_BASE 0x200000ul
#define PROC_STACK_BASE 0x7fc00000ul
#define PROC_KERNEL_STACK_BASE 0xffffffffeffff000ul

#define PROC_ENTRY_FLAGS ((rflags_t){.always_1 = 1, .ie = 1}).raw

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

    void* entry;

    int argc;
    char** argv;

    void* proc_code;
    size_t proc_code_size;

    void* proc_stack;
    size_t proc_stack_size;

    void* proc_kernel_stack;
    size_t proc_kernel_stack_size;

    proc_frame_allocation_t* proc_allocations;
    size_t proc_allocations_size;
    size_t proc_num_allocated_frames;

    pt_entry_t* pml4t;

    uint64_t rsp;

    void* xsaves_buf;
};

extern pcb_t* curr_proc;

void proc_initialise();

size_t proc_exec(const char* path, int argc, char** argv);
size_t proc_exit(size_t code);
