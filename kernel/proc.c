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

static pcb_t* proc_new_pcb(void* proc_code, size_t proc_code_size);
static void proc_free(pcb_t* pcb);

static char** proc_populate_argv(pcb_t* new, int argc, char** argv);

static size_t __attribute__((naked)) proc_spawn_initial(void*, void*, size_t, int, char**);
static size_t proc_spawn(void* entry, void* proc_code, size_t proc_code_size, int argc, char** argv);

static size_t __attribute__((naked)) proc_exit_final();

static pcb_t kernel_proc;
pcb_t* curr_proc = &kernel_proc;

static pid_t next_free_pid = 1;

static size_t exit_code;

size_t proc_exec(const char* path, int argc, char** argv) {
    kernel_log("PROC: Attempting to execute %s.", path);

    void* proc_code = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_2MB);
    size_t proc_code_size = PAGE_SIZE_2MB;

    void* entry = elf_load_file(proc_code, path);
    errorif(entry == NULL, SH_NOT_FOUND, "PROC: Could not execute %s.", path);

    return proc_spawn_initial(entry, proc_code, proc_code_size, argc, argv);
}

static pcb_t* proc_new_pcb(void* proc_code, size_t proc_code_size) {
    pcb_t* new = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);

    *new = (pcb_t){
        .pid = next_free_pid,
        .parent = curr_proc,
        .proc_code = proc_code,
        .proc_code_size = proc_code_size,
        .proc_stack = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_2MB),
        .proc_stack_size = PAGE_SIZE_2MB,
        .proc_kernel_stack = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_2MB),
        .proc_kernel_stack_size = PAGE_SIZE_2MB,
        .proc_allocations = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_2MB),
        .proc_allocations_size = PAGE_SIZE_2MB,
    };

    memset(new->proc_stack, 0, new->proc_stack_size);
    memset(new->proc_kernel_stack, 0, new->proc_kernel_stack_size);
    memset(new->proc_allocations, 0, new->proc_allocations_size);
    new->kernel_rsp = new->proc_kernel_stack + PAGE_SIZE_2MB;

    next_free_pid++;

    return new;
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

    VMM_free_pages_kernelmode(pcb->proc_code, pcb->proc_code_size/PAGE_SIZE_2MB, PAGE_SIZE_2MB);
    VMM_free_pages_kernelmode(pcb->proc_stack, pcb->proc_stack_size/PAGE_SIZE_2MB, PAGE_SIZE_2MB);
    VMM_free_pages_kernelmode(pcb->proc_kernel_stack, pcb->proc_kernel_stack_size/PAGE_SIZE_2MB, PAGE_SIZE_2MB);
    VMM_free_pages_kernelmode(pcb->proc_allocations, pcb->proc_allocations_size/PAGE_SIZE_2MB, PAGE_SIZE_2MB);

    VMM_free_pages_kernelmode((void*)pcb, 1, PAGE_SIZE_4KB);

    // Free all page tables including PML4T
    pt_entry_t* free_pml4t = pcb->pml4t;
    VMM_unmap_region((vaddr_t)NULL, (vaddr_t)(VMM_PHYS_MEM_BASE-1));
    set_pml4t(curr_proc->pml4t);
    VMM_free_pages_kernelmode(free_pml4t, 1, PAGE_SIZE_4KB);
}

static char** proc_populate_argv(pcb_t* new, int argc, char** argv) {
    size_t argv_len = 0;
    for (int i = 0; i < argc; i++) {
        argv_len += strlen(argv[i]) + 1;
    }

    char* curr = new->proc_stack + new->proc_stack_size - argv_len - 1;
    char** new_argv = (void*)curr - (argc * sizeof(char*));
    for (int i = 0; i < argc; i++) {
        new_argv[i] = (void*)strcpy(curr, argv[i]) - new->proc_stack + PROC_STACK_BASE;
        curr += strlen(curr) + 1;
    }

    return new_argv;
}

static size_t __attribute__((naked)) proc_spawn_initial(void*, void*, size_t, int, char**) {
    __asm__ volatile(
        "push rbp;"
        "mov rbp, rsp;"
    );

    // The macros for loading state use $rax to address the struct fields,
    // which causes problems when it gets restored to some other value.
    // To get around this, set curr_proc->gp_regs.rax = curr_proc
    __asm__ volatile("mov rax, %0;" :: "m"(curr_proc));
    FOR_ALL_GP_REGS(SAVE_GP_REG_STATE);
    FOR_ALL_AVX2_REGS(SAVE_AVX2_REG_STATE);

    __asm__ volatile(
        "pushf;"
        "pop %0;"

        "jmp %1;"
        : "=m"(curr_proc->rflags)
        : "g"(proc_spawn)
        : "rax", "rdi", "rsi", "rdx", "rcx", "r8", "r9"
    );
}

static size_t proc_spawn(void* entry, void* proc_code, size_t proc_code_size, int argc, char** argv) {
    pcb_t* new = proc_new_pcb(proc_code, proc_code_size);
    kernel_log("PROC: Spawning new process with PID %d.", new->pid);

    MSR_write(MSR_KERNEL_GS_BASE, (size_t)new);
    curr_proc->pml4t = get_pml4t();
    curr_proc = new;

    char** new_argv = proc_populate_argv(new, argc, argv);
    new->pml4t = VMM_alloc_pml4t();

    VMM_map_page(get_paddr(new->proc_code), (vaddr_t)PROC_CODE_BASE, (pt_entry_t){.p = 1, .rw = 1, .us = 1}, PAGE_SIZE_2MB);
    VMM_map_page(get_paddr(new->proc_stack), (vaddr_t)PROC_STACK_BASE, (pt_entry_t){.p = 1, .rw = 1, .us = 1}, PAGE_SIZE_2MB);

    __asm__ volatile(
        // Ensure stack and base pointers are 16-byte aligned
        "mov rsp, rsi;"
        "and rsp, -16;"
        "mov rbp, rsp;"

        // Enter usermode
        "mov r11, 0x202;"
        "sysretq;"
        :
        : "D"(argc),
          "S"((void*)new_argv - new->proc_stack + PROC_STACK_BASE),
          "c"(entry)
    );

    __builtin_unreachable();
}

size_t proc_exit(size_t code) {
    kernel_log("PROC: Process %d exiting with code %d.", curr_proc->pid, code);

    exit_code = code;
    pcb_t* old_pcb = curr_proc;
    curr_proc = curr_proc->parent;
    MSR_write(MSR_KERNEL_GS_BASE, (size_t)curr_proc);

    proc_free(old_pcb);

    __asm__ volatile("jmp %0" :: "g"(proc_exit_final));
    __builtin_unreachable();
}

static size_t __attribute__((naked)) proc_exit_final() {
    FOR_ALL_GP_REGS(LOAD_GP_REG_STATE);
    FOR_ALL_AVX2_REGS(LOAD_AVX2_REG_STATE);

    __asm__ volatile(
        "push %1;"
        "popf;"

        "mov rax, %0;"
        "leave;"
        "ret;"
        : "=m"(exit_code)
        : "m"(curr_proc->rflags)
    );
}
