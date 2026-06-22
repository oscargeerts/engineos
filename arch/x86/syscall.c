#include <stdint.h>

#include "syscall.h"

#include "asm.h"
#include "gdt.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/kernel.h"
#include "../../kernel/debug.h"
#include "../../kernel/elf.h"
#include "../../kernel/memory.h"
#include "../../kernel/proc.h"

#include "../../shell/shell.h"

void syscalls_initialise() {
    kernel_log("SYSCALL: Initialising System Call MSRs.");

    MSR_write(MSR_IA32_STAR, (GDT_USER_DS_SEGMENT-0x8)<<48 | GDT_KERNEL_CS_SEGMENT<<32);
    MSR_write(MSR_IA32_LSTAR, (size_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, MSR_read(MSR_IA32_SFMASK) | 0x200);

    kernel_log("SYSCALL: Initialised.");
}

void __attribute__((naked)) syscall_entry() {
    __asm__ volatile(
        "mov %0, rsp;"
        "mov %1, rbp;"
        "mov rsp, %2;"
        "mov rbp, %3;"
        "push rdi;"
        "push rsi;"
        "push rcx;"
        "push rdx;"
        "push r8;"
        "push r9;"
        "push r10;"
        "push r11;"
        "call syscall;"
        "pop r11;"
        "pop r10;"
        "pop r9;"
        "pop r8;"
        "pop rdx;"
        "pop rcx;"
        "pop rsi;"
        "pop rdi;"
        "mov %2, rsp;"
        "mov %3, rbp;"
        "mov rsp, %0;"
        "mov rbp, %1;"
        "sysretq;"
        : "+m"(curr_proc->gp_regs.rsp), "+m"(curr_proc->gp_regs.rbp), "+m"(kernel_rsp), "+m"(kernel_rbp)
        :
        : "rax", "rcx", "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11" 
    );
}

size_t __attribute__((sysv_abi)) syscall(size_t rdi, size_t rsi, size_t rdx, size_t rcx, size_t r8, size_t r9) {
    volatile size_t vector;
    __asm__ volatile ("mov %0, rax" : "=m"(vector));

    switch (vector) {
        case SYS_EXEC: return sys_exec((const char*)rdi, (int)rsi, (char**)rdx);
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

size_t sys_exec(const char* path, int argc, char** argv) {
    return proc_exec(path, argc, argv);
}

size_t sys_exit(size_t code) {
    return proc_exit(code);
}

size_t sys_print(size_t location, char* str) {
    errorif(str == NULL, "PRINT: Invalid string pointer");

    (void)location;
    sh_printf("%s", str);

    return 0;
}

size_t sys_gettime() {
    return system_clock_ms();
}

size_t sys_sleep_ms(size_t ms) {
    __asm__ volatile("sti");
    sleep_ms(ms);
    __asm__ volatile("cli");
    return 0;
}

size_t sys_clear_line() {
    sh_clear_current_line();
    return 0;
}

size_t sys_reboot() {
    reboot();
    __builtin_unreachable();
}
