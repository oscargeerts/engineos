#include <stdint.h>

#include "proc.h"
#include "debug.h"
#include "elf.h"
#include "memory.h"

#include "../arch/x86/vmm.h"

static pcb_t processes[2];
volatile pcb_t* curr_process = processes;

static inline void __attribute__((always_inline)) proc_save_state(volatile pcb_t* pcb) {
    // This is a disgusting hack.  Loading the state uses $rax for addressing the struct,
    // meaning that once $rax is loaded the remaining registers are wrong.
    // So, just set pcb->gp_regs.rax = $rax before saving the state
    // This makes everything else far cleaner (i.e. saves having multiple 
    // different X macros), but obviously this needs a better solution.
    __asm__ volatile("mov rax, %0" :: "m"(pcb));

    FOR_ALL_GP_REGS(SAVE_GP_REG_STATE);
    FOR_ALL_AVX2_REGS(SAVE_AVX2_REG_STATE);

    __asm__ volatile("pushfq; pop %0" : "=m"(pcb->rflags));

    pcb->pml4t = get_pml4t();
}

static inline void __attribute__((always_inline)) proc_load_state(pcb_t* volatile pcb) {
    FOR_ALL_GP_REGS(LOAD_GP_REG_STATE);
    FOR_ALL_AVX2_REGS(LOAD_AVX2_REG_STATE);

    __asm__ volatile("push %0; popfq" :: "m"(pcb->rflags));

    set_pml4t(pcb->pml4t);
}

size_t proc_exec(const char* path, int argc, char** argv) {
    proc_save_state(curr_process);

    processes[1].pid = 1;
    processes[1].parent = (pcb_t*)curr_process;
    curr_process = &processes[1];

    kernel_log("PROC: Attempting to execute %s.", path);

    void* procbuf = VMM_alloc_page(PAGE_SIZE_2MB);
    void* filebuf = VMM_alloc_page(PAGE_SIZE_2MB);
    size_t entry = elf_load_file(procbuf, filebuf, path);
    errorif(entry == -1ULL, "PROC: Could not execute %s.", path);

    VMM_map_page(get_paddr_kernel(procbuf), (vaddr_t){.raw = 0x400000}, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, PAGE_SIZE_2MB);

    char** new_argv = (char**)(procbuf + 0x100000);
    char* curr = (char*)procbuf + 0x101000;
    for (argc = 0; argv[argc]; argc++) {
        new_argv[argc] = strcpy(curr, argv[argc]);
        curr += strlen(curr) + 1;
    }

    __asm__ volatile(
        "mov edi, %0;"
        "mov rsi, %1;"
        "mov rcx, %2;"
        "mov r11, 0x202;"
        "mov rsp, %3;"
        "mov rbp, %3;"
        "sysretq;"
        :
        : "r"(argc), "i"(0x500000), "m"(entry), "i"(0x5ffff8)
    );

    __builtin_unreachable();
}

size_t proc_exit(size_t code) {
    kernel_log("PROC: Process %d exiting with code %d.", curr_process->pid, code);

    proc_load_state(curr_process->parent);
    curr_process = curr_process->parent;

    return code;
}
