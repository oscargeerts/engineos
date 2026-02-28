#include <stdint.h>

#include "syscall.h"
#include "msr.h"
#include "time.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

#include "../../fs/elf.h"

#include "../../shell/shell.h"

static void* parent_rsp = NULL;
static void* parent_rbp = NULL;

void syscalls_initialise() {
    kernel_log("SYSCALL: Initialising System Call MSRs.");

    MSR_write(MSR_IA32_EFER, MSR_read(MSR_IA32_EFER) | 0x1);
    MSR_write(MSR_IA32_STAR, (USER_DATA_SEG-0x8)<<48 | KERNEL_CODE_SEG<<32);
    MSR_write(MSR_IA32_LSTAR, (uint64_t)syscall_entry);
    MSR_write(MSR_IA32_SFMASK, MSR_read(MSR_IA32_SFMASK) | 0x200);

    kernel_log("SYSCALL: Initialised.");
}

void __attribute__((naked)) syscall_entry() {
    __asm__ volatile(
        "push rbx\n\t"
        "push rcx\n\t"
        "push rdx\n\t"
        "push rdi\n\t"
        "push rsi\n\t"
        "push r8\n\t"
        "push r9\n\t"
        "push r10\n\t"
        "push r12\n\t"
        "push r13\n\t"
        "push r14\n\t"
        "push r15\n\t"
        "call syscall\n\t"
        "pop r15\n\t"
        "pop r14\n\t"
        "pop r13\n\t"
        "pop r12\n\t"
        "pop r10\n\t"
        "pop r9\n\t"
        "pop r8\n\t"
        "pop rsi\n\t"
        "pop rdi\n\t"
        "pop rdx\n\t"
        "pop rcx\n\t"
        "pop rbx\n\t"
        "sysretq\n\t"
    );
}

uint64_t syscall(uint64_t rdi, uint64_t rsi, uint64_t rdx, uint64_t rcx, uint64_t r8, uint64_t r9) {
    volatile uint64_t vector = -1ULL;
    __asm__ ("mov %0, rax" :: "m"(vector));

    kernel_log("SYSCALL: System call %d invoked.", vector);

    switch (vector) {
        case SYS_EXEC: return sys_exec((const char*)rdi, 0, (char**)rsi);
        case SYS_EXIT: return sys_exit((int)rdi);
        case SYS_PRINT: return sys_print(rdi, (char*)rsi);
        case SYS_GETTIME: return sys_gettime();
        case SYS_SLEEP_MS: return sys_sleep_ms(rdi);
        case SYS_CLEAR_LINE: return sys_clear_line();
    }

    (void)rdx; (void)rcx; (void)r8; (void)r9;

    return -1ULL;
}

uint64_t sys_exec(const char* path, int argc, char** argv) {
    uint8_t __attribute__ ((aligned(PAGE_SIZE))) progbuf[PAGE_SIZE], filebuf[PAGE_SIZE];

    __asm__ volatile(
        "mov %0, rsp\n\t"
        "mov %1, rbp"
        : "=m"(parent_rsp), "=m"(parent_rbp)
    );

    kernel_log("EXEC: Attempting to execute %s.", path);

    if (argc == 0) while (argv[argc]) {argc++;}

    void* entry = (void*)elf_load_file(progbuf, filebuf, path);
    errorif((uint64_t)entry == -1ULL, "EXEC: Could not execute %s.", path);

    __asm__ volatile(
        "mov rcx, %0\n\t"
        "mov edi, %1\n\t"
        "mov rsi, %2\n\t"
        "mov r11, 0x202\n\t"
        "sysretq"
        :
        : "m"(entry), "m"(argc), "m"(argv)
    );

    __builtin_unreachable();
}

uint64_t sys_exit(int code) {
    errorif(parent_rbp == NULL || parent_rsp == NULL, "EXIT: Invalid process.");

    kernel_log("EXEC: Exiting current process.");

    __asm__ volatile(
        "xor eax, eax\n\t"
        "mov edx, %0\n\t"
        "mov rsp, %1\n\t"
        "mov rbp, %2\n\t"
        "sti\n\t"
        "leave\n\t"
        "ret\n\t"
        : "=m"(code)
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
