#include <stdint.h>

#include "syscall.h"
#include "msr.h"

#include "../../kernel/print.h"

#include "../../shell/shell.h"

void syscalls_initialise() {
    kernel_log("SYSCALLS: Initialising System Call MSRs.");

    MSR_write(MSR_IA32_SYSENTER_CS, USER_CODE_SEG);
    MSR_write(MSR_IA32_EFER, MSR_read(MSR_IA32_EFER) | 0x1);
    MSR_write(MSR_IA32_STAR, (USER_DATA_SEG-0x8)<<48 | KERNEL_CODE_SEG<<32);
    MSR_write(MSR_IA32_LSTAR, (uint64_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, MSR_read(MSR_IA32_SFMASK) | 0x200);

    kernel_log("SYSCALLS: Initialised.");
}

void syscall_entry() {
    kernel_log("System call invoked.");
    sh_printf("System call.\n");

    kernel_log("Returing from system call");
    __asm__ volatile("Rex.W sysret");
}
