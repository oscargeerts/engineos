#include <stdint.h>

#include "syscall.h"
#include "msr.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/kernel.h"
#include "../../kernel/debug.h"
#include "../../kernel/elf.h"
#include "../../kernel/memory.h"

#include "../../shell/shell.h"

static void* parent_rsp = NULL;
static void* parent_rbp = NULL;

void syscalls_initialise() {
    kernel_log("SYSCALL: Initialising System Call MSRs.");

    MSR_write(MSR_IA32_STAR, (USER_DATA_SEG-0x8)<<48 | KERNEL_CODE_SEG<<32);
    MSR_write(MSR_IA32_LSTAR, (uint64_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, MSR_read(MSR_IA32_SFMASK) | 0x200);

    kernel_log("SYSCALL: Initialised.");
}

void __attribute__((naked)) syscall_entry() {
    __asm__ volatile(
        "push rcx;"
        "push rdx;"
        "push rdi;"
        "push rsi;"
        "push r8;"
        "push r9;"
        "push r10;"
        "push r11;"
        "call syscall;"
        "pop r11;"
        "pop r10;"
        "pop r9;"
        "pop r8;"
        "pop rsi;"
        "pop rdi;"
        "pop rdx;"
        "pop rcx;"
        "sysretq;"
    );
}

uint64_t __attribute__((sysv_abi)) syscall(uint64_t rdi, uint64_t rsi, uint64_t rdx, uint64_t rcx, uint64_t r8, uint64_t r9) {
    volatile uint64_t vector = -1ULL;
    __asm__ volatile ("mov %0, rax" :: "m"(vector));

    switch (vector) {
        case SYS_EXEC: return sys_exec((const char*)rdi, 0, (char**)rsi);
        case SYS_EXIT: return sys_exit(rdi);
        case SYS_PRINT: return sys_print(rdi, (char*)rsi);
        case SYS_GETTIME: return sys_gettime();
        case SYS_SLEEP_MS: return sys_sleep_ms(rdi);
        case SYS_CLEAR_LINE: return sys_clear_line();
        case SYS_REBOOT: return sys_reboot();
    }

    (void)rdx;
    (void)rcx;
    (void)r8;
    (void)r9;

    kernel_log("SYSCALL: Invalid system call %d invoked.", vector);
    return -1ULL;
}

uint64_t sys_exec(const char* path, int argc, char** argv) {
    static uint8_t __attribute__ ((aligned(PAGE_SIZE_2MB))) progbuf[PAGE_SIZE_2MB], filebuf[PAGE_SIZE_2MB];

    __asm__ volatile(
        "mov %0, rsp;"
        "mov %1, rbp;"
        : "=m"(parent_rsp), "=m"(parent_rbp)
    );

    kernel_log("EXEC: Attempting to execute %s.", path);
    void* entry = (void*)elf_load_file(progbuf, filebuf, path);
    errorif((uint64_t)entry == -1ULL, "EXEC: Could not execute %s.", path);

    //static pt_entry_t __attribute__((aligned(PT_SIZE))) pdpt[PT_ENTRIES], pdt[PT_ENTRIES];
    //VMM_map_task_space(pdpt, pdt, progbuf);
    VMM_map_page(get_paddr(progbuf), (vaddr_t){.raw = 0x400000}, (pt_entry_t){.present = 1, .writable = 1, .usermode = 1}, PAGE_SIZE_2MB);

    char** new_argv = (char**)(progbuf + 0x100000);
    char* curr = (char*)progbuf + 0x101000;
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

uint64_t sys_exit(uint64_t code) {
    errorif(parent_rbp == NULL || parent_rsp == NULL, "EXIT: Invalid process.");

    kernel_log("EXEC: Exiting current process.");

    __asm__ volatile(
        "mov rsp, %1;"
        "mov rbp, %2;"
        "mov rax, %0;"
        "leave;"
        "sti;"
        "ret;"
        : "=r"(code)
        : "m"(parent_rsp), "m"(parent_rbp)
    );

    __builtin_unreachable();
}

uint64_t sys_print(uint64_t location, char* str) {
    errorif(str == NULL, "PRINT: Invalid string pointer");

    (void)location;
    sh_printf("%s", str);

    return 0;
}

uint64_t sys_gettime() {
    return system_clock_ms;
}

uint64_t sys_sleep_ms(uint64_t ms) {
    __asm__ volatile("sti");
    sleep_ms(ms);
    __asm__ volatile("cli");
    return 0;
}

uint64_t sys_clear_line() {
    sh_clear_current_line();
    return 0;
}

uint64_t sys_reboot() {
    reboot();
    __builtin_unreachable();
}
