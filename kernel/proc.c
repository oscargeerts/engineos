#include <stdint.h>

#include "proc.h"
#include "debug.h"
#include "display.h"
#include "elf.h"
#include "macros.h"
#include "memory.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../shell/shell.h"

static pcb_t* proc_new_pcb(int argc, char** argv);
static void proc_free_pcb(pcb_t* pcb);

static void proc_free(pcb_t* pcb);

static char** proc_populate_argv(pcb_t* new);

static size_t proc_spawn(pcb_t* new);

static pcb_t kernel_proc;
pcb_t* curr_proc = &kernel_proc;

static pid_t next_free_pid = 1;

size_t proc_exec(const char* path, int argc, char** argv) {
    kernel_log("PROC: Attempting to execute %s.", path);

    pcb_t* new = proc_new_pcb(argc, argv);

    new->entry = elf_load_file(new, path);
    if (new->entry == NULL) {
        debug_log_printf("PROC: Could not execute %s.", path);
        proc_free_pcb(new);
        return SH_NOT_FOUND;
    }

    return proc_spawn(new);
}

static pcb_t* proc_new_pcb(int argc, char** argv) {
    pcb_t* new = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);

    *new = (pcb_t){
        .pid = next_free_pid,
        .parent = curr_proc,
        .argc = argc,
        .argv = argv,
        .proc_stack = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_2MB),
        .proc_stack_size = PAGE_SIZE_2MB,
        .proc_kernel_stack = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB),
        .proc_kernel_stack_size = PAGE_SIZE_4KB,
        .proc_allocations = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB),
        .proc_allocations_size = PAGE_SIZE_4KB,
        .xsaves_buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB),
    };

    memset(new->proc_stack, 0, new->proc_stack_size);
    memset(new->proc_allocations, 0, new->proc_allocations_size);
    new->kernel_rsp = new->proc_kernel_stack + new->proc_kernel_stack_size;

    next_free_pid++;

    return new;
}

static void proc_free_pcb(pcb_t* pcb) {
    VMM_free_pages_kernelmode(pcb->proc_code, pcb->proc_code_size/PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    VMM_free_pages_kernelmode(pcb->proc_stack, pcb->proc_stack_size/PAGE_SIZE_2MB, PAGE_SIZE_2MB);
    VMM_free_pages_kernelmode(pcb->proc_kernel_stack, pcb->proc_kernel_stack_size/PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    VMM_free_pages_kernelmode(pcb->proc_allocations, pcb->proc_allocations_size/PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    VMM_free_pages_kernelmode(pcb->xsaves_buf, 1, PAGE_SIZE_4KB);

    VMM_free_pages_kernelmode((void*)pcb, 1, PAGE_SIZE_4KB);
}

static void proc_free(pcb_t* pcb) {
    kernel_log("PROC: Freeing memory associated with Process %d.", pcb->pid);

    // Free all unfreed allocations
    for (size_t i = 0; i < pcb->proc_allocations_size / sizeof(proc_frame_allocation_t); i++) {
        if (!pcb->proc_num_allocated_frames) break;
        if (!pcb->proc_allocations[i].n) continue;

        PMM_free_frames(pcb->proc_allocations[i].base, pcb->proc_allocations[i].n);
        pcb->proc_num_allocated_frames -= pcb->proc_allocations[i].n;
    }

    // Free all page tables including PML4T
    VMM_unmap_region((vaddr_t)NULL, (vaddr_t)VMM_PHYS_MEM_BASE);
    set_pml4t(curr_proc->pml4t);
    VMM_free_pages_kernelmode(pcb->pml4t, 1, PAGE_SIZE_4KB);

    proc_free_pcb(pcb);
}

static char** proc_populate_argv(pcb_t* new) {
    size_t argv_len = 0;
    for (int i = 0; i < new->argc; i++) {
        argv_len += strlen(new->argv[i]) + 1;
    }

    char* curr = new->proc_stack + new->proc_stack_size - argv_len - 1;
    char** new_argv = (void*)curr - (new->argc * sizeof(char*));
    for (int i = 0; i < new->argc; i++) {
        new_argv[i] = (void*)strcpy(curr, new->argv[i]) - new->proc_stack + (void*)PROC_STACK_BASE;
        curr += strlen(curr) + 1;
    }

    return new_argv;
}

static __attribute__((noreturn)) size_t proc_spawn(pcb_t* new) {
    kernel_log("PROC: Spawning new process with PID %d.", new->pid);

    for_all_callee_saved_regs(push_gp_reg);
    push_flags();
    __asm__ volatile("mov %0, rsp" : "=m"(curr_proc->rsp));
    xsaves(curr_proc->xsaves_buf);

    write_kernel_gs_base((size_t)new);
    curr_proc->pml4t = get_pml4t();
    curr_proc = new;

    char** new_argv = proc_populate_argv(new);

    new->pml4t = VMM_alloc_pml4t();

    paddr_t proc_paddr = get_paddr(new->proc_code);
    VMM_map_region(proc_paddr, proc_paddr + new->proc_code_size, (vaddr_t)(PROC_CODE_BASE - proc_paddr), (pt_entry_t){.p = 1, .rw = 1, .us = 1});
    VMM_map_page(get_paddr(new->proc_stack), (vaddr_t)PROC_STACK_BASE, (pt_entry_t){.p = 1, .rw = 1, .us = 1}, PAGE_SIZE_2MB);

    __asm__ volatile(
        "mov rsp, rsi;" // Ensure stack and base pointers are 16-byte aligned
        "and rsp, -16;"
        "mov rbp, rsp;"

        "mov r11, 0x202;" // Enter usermode
        "sysretq;"
        :: "D"(new->argc), "S"((void*)new_argv - new->proc_stack + PROC_STACK_BASE), "c"(new->entry)
    );

    unreachable();
}

size_t proc_exit(size_t code) {
    static size_t exit_code;

    kernel_log("PROC: Process %d exiting with code %d.", curr_proc->pid, code);

    exit_code = code;
    pcb_t* old_pcb = curr_proc;
    curr_proc = curr_proc->parent;
    write_kernel_gs_base((size_t)curr_proc);

    proc_free(old_pcb);

    xrstors(curr_proc->xsaves_buf);
    __asm__ volatile("mov rsp, %0" :: "m"(curr_proc->rsp));
    pop_flags();
    for_all_callee_saved_regs(pop_gp_reg);

    __asm__ volatile(
        "mov rax, %0;"
        "leave;"
        "ret;"
        :: "g"(exit_code)
    );

    unreachable();
}
