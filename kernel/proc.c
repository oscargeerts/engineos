#include <stdint.h>

#include "proc.h"
#include "debug.h"
#include "display.h"
#include "elf.h"
#include "macros.h"
#include "memory.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/cpu_info.h"
#include "../arch/x86/gdt.h"
#include "../arch/x86/msr.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/time.h"
#include "../arch/x86/vmm.h"

#include "../shell/shell.h"

static tcb_t* proc_new_tcb(int argc, char** argv);
static void proc_free_tcb(tcb_t* tcb);

static void proc_free(tcb_t* tcb);

static char** proc_populate_argv(tcb_t* tcb, int argc, char** argv);

static size_t proc_spawn(tcb_t* new);

tcb_t kernel_proc;

static pid_t next_free_pid = 1;

void proc_initialise() {
    kernel_log("PROC: Initialising System Call MSRs and Kernel Process fields.");

    wrmsr(MSR_IA32_STAR, (GDT_USER_DS_SEGMENT-0x8)<<48 | GDT_KERNEL_CS_SEGMENT<<32);
    wrmsr(MSR_IA32_LSTAR, (size_t)syscall_entry);
    wrmsr(MSR_IA32_SFMASK, (rflags_t){.tf = 1, .ie = 1, .df = 1, .ac = 1}.raw);

    kernel_proc.xsaves_buf = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);
    memset(kernel_proc.xsaves_buf, 0, PAGE_SIZE_4KB);

    cpu_info->curr_proc = &kernel_proc;
}

size_t proc_exec(const char* path, int argc, char** argv) {
    kernel_log("PROC: Attempting to execute %s.", path);

    tcb_t* new = proc_new_tcb(argc, argv);

    new->file = ext4_read_file(path);
    errorif(new->file == NULL, proc_free_tcb(new); return SH_NOT_FOUND, "PROC: Could not execute %s.", path);
    errorif(elf_check_header(new->file->buf) == -1, proc_free_tcb(new); return SH_NOT_FOUND, "PROC: Could not execute %s.", path);

    return proc_spawn(new);
}

static tcb_t* proc_new_tcb(int argc, char** argv) {
    tcb_t* new = VMM_alloc_pages_kernelmode(1, PAGE_SIZE_4KB);

    *new = (tcb_t){
        .pid = next_free_pid,
        .parent = cpu_info->curr_proc,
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

    new->argv = proc_populate_argv(new, argc, argv);
    new->cr3 = get_paddr_direct(new->pml4t);

    next_free_pid++;

    return new;
}

static char** proc_populate_argv(tcb_t* tcb, int argc, char** argv) {
    stac();
    size_t argv_len = 0;
    for (int i = 0; i < argc; i++) {
        argv_len += strlen(argv[i]) + 1;
    }

    char* curr = tcb->proc_stack + tcb->proc_stack_size - argv_len - 1;
    char** new_argv = (void*)curr - (argc * sizeof(char*));
    for (int i = 0; i < argc; i++) {
        new_argv[i] = (void*)strcpy(curr, argv[i]) - tcb->proc_stack + (void*)PROC_STACK_BASE;
        curr += strlen(curr) + 1;
    }
    clac();

    return (void*)new_argv - tcb->proc_stack + (void*)PROC_STACK_BASE;
}

static void proc_free_tcb(tcb_t* tcb) {
    VMM_free_pages_kernelmode(tcb->proc_stack, num_pages(tcb->proc_stack_size));
    VMM_free_pages_kernelmode(tcb->proc_kernel_stack, num_pages(tcb->proc_kernel_stack_size));
    VMM_free_pages_kernelmode(tcb->proc_allocations, num_pages(tcb->proc_allocations_size));
    VMM_free_pages_kernelmode(tcb->pml4t, 1);
    VMM_free_pages_kernelmode(tcb->xsaves_buf, 1);

    if (tcb->file) ext4_close_file(tcb->file);

    VMM_free_pages_kernelmode(tcb, 1);
}

static void proc_free(tcb_t* tcb) {
    kernel_log("PROC: Freeing memory associated with Process %d.", tcb->pid);

    // Free all unfreed allocations
    for (size_t i = 0; i < tcb->proc_allocations_size / sizeof(proc_frame_allocation_t); i++) {
        if (!tcb->proc_num_allocated_frames) break;
        if (!tcb->proc_allocations[i].n) continue;

        PMM_free_frames(tcb->proc_allocations[i].base, tcb->proc_allocations[i].n);
        tcb->proc_num_allocated_frames -= tcb->proc_allocations[i].n;
    }

    // Free all page tables
    VMM_unmap_region(NULL, VMM_PHYS_MEM_BASE);
    set_reg(cr3, cpu_info->curr_proc->cr3);

    // Free kernel process structures
    proc_free_tcb(tcb);
}

static size_t proc_spawn(tcb_t* new) {
    kernel_log("PROC: Spawning new process with PID %d.", new->pid);

    for_all_callee_saved_regs(push_gp_reg);
    save_stack(cpu_info->curr_proc->rsp);
    xsaves(cpu_info->curr_proc->xsaves_buf);

    cpu_info->curr_proc->cr3 = get_reg(cr3);
    cpu_info->curr_proc->child = new;

    set_reg(cr3, new->cr3);
    cpu_info->kernel_rsp = new->proc_kernel_stack + new->proc_kernel_stack_size;
    cpu_info->curr_proc = new;

    new->entry = elf_load_program(new);

    paddr_t stack_paddr = get_paddr_direct(new->proc_stack);
    VMM_map_region(stack_paddr, new->proc_stack_size, PROC_STACK_BASE - stack_paddr, (pt_entry_t){.p = 1, .rw = 1, .us = 1, .xd = 1});

    set_stack(align_down((size_t)new->argv, 0x10));

    // Enter usermode
    __asm__ volatile(
        "mov r11, %3;"
        "swapgs;"
        "sysretq;"
        :: "c"(new->entry), "D"(new->argc), "S"(new->argv), "i"(PROC_ENTRY_FLAGS)
    );

    __asm__ volatile (".global proc_exit; proc_exit:");
/*
 * We need the compiler to clean up after itself after a process runs, and it can't know
 * how to do that unless we exit from the same function that spawns a process.  Therefore,
 * we set a global label (^), and call "proc_exit" by jumping there (or through sys_exit).
 * Note we must get the exit code directly from rdi.
 *
 * Read this section as a distinct function to proc_spawn, because it is.
size_t proc_exit(size_t code) {                                                             */
    static tcb_t* old_tcb;
    size_t code = get_reg(rdi);

    kernel_log("PROC: Process %d exiting with code %d.", cpu_info->curr_proc->pid, code);

    old_tcb = cpu_info->curr_proc;
    tcb_t* parent = old_tcb->parent;
    cpu_info->curr_proc = parent;
    cpu_info->kernel_rsp = parent->proc_kernel_stack + parent->proc_kernel_stack_size;

    xrstors(cpu_info->curr_proc->xsaves_buf);
    set_stack(cpu_info->curr_proc->rsp);
    for_all_callee_saved_regs(pop_gp_reg);

    proc_free(old_tcb);

    return code;
}

void proc_register_allocation(tcb_t* tcb, paddr_t base, size_t n) {
    proc_frame_allocation_t* alloc_table = tcb->proc_allocations;
    for (size_t i = 0; i < tcb->proc_allocations_size / sizeof(proc_frame_allocation_t); i++) {
        if (alloc_table[i].n) continue;

        alloc_table[i] = (proc_frame_allocation_t){.base = base, .n = n};
        tcb->proc_num_allocated_frames += n;
        break;
    }
}

void proc_unregister_allocation(tcb_t* tcb, paddr_t base, size_t n) {
    proc_frame_allocation_t* alloc_table = tcb->proc_allocations;
    for (size_t i = 0; i < tcb->proc_allocations_size / sizeof(proc_frame_allocation_t); i++) {
        if (alloc_table[i].base != base) continue;

        alloc_table[i] = (proc_frame_allocation_t){};
        tcb->proc_num_allocated_frames -= n;
        break;
    }
}
