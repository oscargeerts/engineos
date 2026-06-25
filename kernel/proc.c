#include <stdint.h>

#include "proc.h"
#include "debug.h"
#include "elf.h"
#include "memory.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

static inline void __attribute__((always_inline)) proc_save_state(pcb_t* pcb);
static inline void __attribute__((always_inline)) proc_load_state(pcb_t* pcb);

static pcb_t* proc_new_pcb();

static pcb_t kernel_proc;
pcb_t* curr_proc = &kernel_proc;

static pid_t next_free_pid = 1;

static inline void __attribute__((always_inline)) proc_save_state(pcb_t* pcb) {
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

static inline void __attribute__((always_inline)) proc_load_state(pcb_t* pcb) {
    FOR_ALL_GP_REGS(LOAD_GP_REG_STATE);
    FOR_ALL_AVX2_REGS(LOAD_AVX2_REG_STATE);

    __asm__ volatile("push %0; popfq" :: "m"(pcb->rflags));

    set_pml4t(pcb->pml4t);
}

static pcb_t* proc_new_pcb() {
    pcb_t* new = VMM_alloc_page(PAGE_SIZE_4KB);

    *new = (pcb_t){
        .pid = next_free_pid,
        .parent = curr_proc,
        .proc_code = VMM_alloc_page(PAGE_SIZE_2MB),
        .proc_code_size = PAGE_SIZE_2MB,
        .proc_stack = VMM_alloc_page(PAGE_SIZE_2MB),
        .proc_stack_size = PAGE_SIZE_2MB,
        .proc_kernel_stack = VMM_alloc_page(PAGE_SIZE_2MB),
        .proc_kernel_stack_size = PAGE_SIZE_2MB
    };

    memset(new->proc_stack, 0, new->proc_stack_size);
    memset(new->proc_kernel_stack, 0, PAGE_SIZE_2MB);
    new->kernel_rsp = new->proc_kernel_stack + PAGE_SIZE_2MB;

    next_free_pid++;

    return new;
}

static char** proc_init_argv(pcb_t* new, int argc, char** argv) {
    size_t argv_len = 0;
    for (int i = 0; i < argc; i++) {
        argv_len += strlen(argv[i]) + 1;
    }

    char* curr = new->proc_stack + new->proc_stack_size - argv_len - 1;
    char** new_argv = (void*)curr - (argc * sizeof(char*));
    for (int i = 0; i < argc; i++) {
        new_argv[i] = strcpy(curr, argv[i]);
        curr += strlen(curr) + 1;
    }

    return new_argv;
}

size_t proc_exec(const char* path, int argc, char** argv) {
    proc_save_state(curr_proc);

    kernel_log("PROC: Attempting to execute %s.", path);

    pcb_t* new = proc_new_pcb();
    MSR_write(MSR_KERNEL_GS_BASE, (size_t)new);
    curr_proc = new;

    void* filebuf = VMM_alloc_page(PAGE_SIZE_2MB);
    size_t entry = elf_load_file(new->proc_code, filebuf, path);
    VMM_free_page(filebuf, PAGE_SIZE_2MB);
    errorif(entry == -1ULL, -1, "PROC: Could not execute %s.", path);

    char** new_argv = proc_init_argv(new, argc, argv);

    curr_proc->pml4t = VMM_alloc_pml4t();
    VMM_map_page(get_paddr(new->proc_code), (vaddr_t){.ptr = PROC_CODE_BASE}, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, PAGE_SIZE_2MB);
    VMM_map_page(get_paddr(new->proc_stack), (vaddr_t){.ptr = PROC_STACK_BASE}, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, PAGE_SIZE_2MB);

    __asm__ volatile(
        "mov edi, %0;"
        "mov rsi, %1;"
        "mov rcx, %2;"
        "mov r11, 0x202;"
        "mov rsp, %1;"
        "mov rbp, %1;"
        "sysretq;"
        :
        : "r"(argc), "r"((void*)new_argv - new->proc_stack + PROC_STACK_BASE), "r"(entry)
    );

    __builtin_unreachable();
}

size_t proc_exit(size_t code) {
    static size_t exit_code;
    static pt_entry_t* free_pml4t;

    kernel_log("PROC: Process %d exiting with code %d.", curr_proc->pid, code);

    exit_code = code;
    pcb_t* free = curr_proc;
    curr_proc = curr_proc->parent;

    VMM_free_page(free->proc_code, PAGE_SIZE_2MB);
    VMM_free_page(free->proc_stack, PAGE_SIZE_2MB);
    VMM_free_page(free->proc_kernel_stack, PAGE_SIZE_2MB);
    free_pml4t = free->pml4t;
    VMM_free_page((void*)free, PAGE_SIZE_4KB);

    proc_load_state(curr_proc);

    VMM_free_page(free_pml4t, PAGE_SIZE_4KB);

    return exit_code;
}
