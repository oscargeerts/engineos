#pragma once

#include <stddef.h>

#include "../arch/x86/vmm.h"

#include "../fs/ext4.h"

#define PROC_CODE_BASE 0x200000ul
#define PROC_STACK_BASE 0x7fc00000ul
#define PROC_KERNEL_STACK_BASE 0xffffffff7ffff000ul

#define PROC_ENTRY_FLAGS ((rflags_t){.always_1 = 1, .ie = 1}).raw

typedef size_t pid_t;

typedef struct {
    paddr_t base;
    size_t n;
} proc_frame_allocation_t;

typedef struct tcb tcb_t;
struct __attribute__((aligned(32))) tcb {
    pid_t pid;
    tcb_t* next;
    tcb_t* parent;
    tcb_t* child;

    void* entry;

    int argc;
    char** argv;

    FILE* file;

    void* proc_stack;
    size_t proc_stack_size;

    void* proc_kernel_stack;
    size_t proc_kernel_stack_size;

    void* tls;
    size_t tls_size;

    proc_frame_allocation_t* proc_allocations;
    size_t proc_allocations_size;
    size_t proc_num_allocated_frames;

    pt_entry_t* pml4t;
    paddr_t cr3;

    void* rsp;
    void* kernel_rsp;

    void* xsaves_buf;
};

extern tcb_t kernel_proc;

void proc_initialise();

size_t proc_exec(const char* path, int argc, char** argv);
extern size_t (*proc_exit(size_t));

void proc_register_allocation(tcb_t* tcb, paddr_t base, size_t n);
void proc_unregister_allocation(tcb_t* tcb, paddr_t base, size_t n);
