#include <stdint.h>

#include "syscall.h"
#include "msr.h"

#include "../../kernel/debug.h"
#include "../../kernel/print.h"

#include "../../shell/shell.h"

void syscalls_initialise() {
    kernel_log("SYSCALLS: Initialising System Call MSRs.");

    MSR_write(MSR_IA32_EFER, MSR_read(MSR_IA32_EFER) | 0x1);
    MSR_write(MSR_IA32_STAR, (USER_DATA_SEG-0x8)<<48 | KERNEL_CODE_SEG<<32);
    MSR_write(MSR_IA32_LSTAR, (uint64_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, MSR_read(MSR_IA32_SFMASK) | 0x200);

    kernel_log("SYSCALLS: Initialised.");
}

void syscall_entry() {
    void (*syscall_ptr)(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t) = syscall;
    __asm__ volatile("call %0; sysretq" :: "m"(syscall_ptr) : "rax", "rdx", "rcx", "rdi", "rsi", "r8", "r9", "r10", "r11", "memory", "cc");
}

void syscall(uint64_t rdi, uint64_t rsi, uint64_t rdx, uint64_t rcx, uint64_t r8, uint64_t r9) {
    uint64_t vector;
    __asm__ ("mov %0, rax" :: "m"(vector));

    kernel_log("System call invoked.");

    kp_printf("%s\n", (char*)rsi);

    (void)rdi; (void)rdx; (void)rcx; (void)r8; (void)r9;

    kernel_log("Returning from system call.");
}
