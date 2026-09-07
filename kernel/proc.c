#include <stdint.h>

#include "proc.h"
#include "debug.h"
#include "display.h"
#include "elf.h"
#include "macros.h"
#include "memory.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/gdt.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../shell/shell.h"

static pcb_t* proc_new_pcb(int argc, char** argv);
static void proc_free_pcb(pcb_t* pcb);

static void proc_free(pcb_t* pcb);

static char** proc_populate_argv(pcb_t* pcb, int argc, char** argv);

static size_t proc_spawn(pcb_t* new);

static pcb_t kernel_proc;
pcb_t* curr_proc = &kernel_proc;

static pid_t next_free_pid = 1;

void proc_initialise() {
    kernel_log("PROC: Initialising System Call MSRs and Kernel Process fields.");

    MSR_write(MSR_IA32_STAR, (GDT_USER_DS_SEGMENT-0x8)<<48 | GDT_KERNEL_CS_SEGMENT<<32);
    MSR_write(MSR_IA32_LSTAR, (size_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, (rflags_t){.tf = 1, .ie = 1, .df = 1}.raw);

    kernel_proc.xsaves_buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);
    memset(kernel_proc.xsaves_buf, 0, PAGE_SIZE_4KB);
}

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
        .proc_stack = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_2MB),
        .proc_stack_size = PAGE_SIZE_2MB,
        .proc_kernel_stack = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB),
        .proc_kernel_stack_size = PAGE_SIZE_4KB,
        .proc_allocations = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB),
        .proc_allocations_size = PAGE_SIZE_4KB,
        .pml4t = VMM_alloc_pml4t(),
        .xsaves_buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB),
    };

    // Process stack must be cleared before placing argv there
    memset(new->proc_stack, 0, new->proc_stack_size);
    memset(new->proc_allocations, 0, new->proc_allocations_size);
    memset(new->xsaves_buf, 0, PAGE_SIZE_4KB);

    new->kernel_rsp = new->proc_kernel_stack + new->proc_kernel_stack_size;
    new->argv = proc_populate_argv(new, argc, argv);
    new->cr3 = get_paddr_direct(new->pml4t);

    next_free_pid++;

    return new;
}

static char** proc_populate_argv(pcb_t* pcb, int argc, char** argv) {
    size_t argv_len = 0;
    for (int i = 0; i < argc; i++) {
        argv_len += strlen(argv[i]) + 1;
    }

    char* curr = pcb->proc_stack + pcb->proc_stack_size - argv_len - 1;
    char** new_argv = (void*)curr - (argc * sizeof(char*));
    for (int i = 0; i < argc; i++) {
        new_argv[i] = (void*)strcpy(curr, argv[i]) - pcb->proc_stack + (void*)PROC_STACK_BASE;
        curr += strlen(curr) + 1;
    }

    return (void*)new_argv - pcb->proc_stack + (void*)PROC_STACK_BASE;
}

static void proc_free_pcb(pcb_t* pcb) {
    VMM_free_pages_kernelmode(pcb->proc_code, pcb->proc_code_size/PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    VMM_free_pages_kernelmode(pcb->proc_stack, pcb->proc_stack_size/PAGE_SIZE_2MB, PAGE_SIZE_2MB);
    VMM_free_pages_kernelmode(pcb->proc_kernel_stack, pcb->proc_kernel_stack_size/PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    VMM_free_pages_kernelmode(pcb->proc_allocations, pcb->proc_allocations_size/PAGE_SIZE_4KB, PAGE_SIZE_4KB);
    VMM_free_pages_kernelmode(pcb->pml4t, 1, PAGE_SIZE_4KB);
    VMM_free_pages_kernelmode(pcb->xsaves_buf, 1, PAGE_SIZE_4KB);

    VMM_free_pages_kernelmode(pcb, 1, PAGE_SIZE_4KB);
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

    // Free all page tables
    VMM_unmap_region(NULL, VMM_PHYS_MEM_BASE);
    set_cr3(curr_proc->cr3);

    // Free kernel process structures
    proc_free_pcb(pcb);
}

static __attribute__((noreturn)) size_t proc_spawn(pcb_t* new) {
    kernel_log("PROC: Spawning new process with PID %d.", new->pid);

    cpu_save_state(curr_proc);

    write_kernel_gs_base(new);
    curr_proc->cr3 = get_cr3();
    set_cr3(new->cr3);
    curr_proc = new;

    paddr_t proc_paddr = get_paddr_direct(new->proc_code);
    VMM_map_region(proc_paddr, new->proc_code_size, PROC_CODE_BASE - proc_paddr, (pt_entry_t){.p = 1, .rw = 1, .us = 1});
    paddr_t stack_paddr = get_paddr_direct(new->proc_stack);
    VMM_map_region(stack_paddr, new->proc_stack_size, PROC_STACK_BASE - stack_paddr, (pt_entry_t){.p = 1, .rw = 1, .us = 1});

    __asm__ volatile(
        "mov rsp, rsi;" // Ensure stack pointer is 16-byte aligned
        "and rsp, -16;"

        "mov r11, %3;" // Enter usermode
        "sysretq;"
        :: "c"(new->entry), "D"(new->argc), "S"(new->argv), "i"(PROC_ENTRY_FLAGS)
    );

    unreachable();
}

size_t proc_exit(size_t code) {
    static size_t exit_code;

    kernel_log("PROC: Process %d exiting with code %d.", curr_proc->pid, code);

    exit_code = code;
    pcb_t* old_pcb = curr_proc;
    curr_proc = curr_proc->parent;
    write_kernel_gs_base(curr_proc);

    cpu_load_state(curr_proc);

    proc_free(old_pcb);

    __asm__ volatile(
        "mov rax, %0;"
        "leave;"
        "ret;"
        :: "g"(exit_code)
    );

    unreachable();
}
