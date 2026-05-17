#pragma once

#include <stdint.h>

#define MSR_IA32_SYSENTER_CS 0x174
#define MSR_IA32_EFER 0xc0000080
#define MSR_IA32_STAR 0xc0000081
#define MSR_IA32_LSTAR 0xc0000082
#define MSR_IA32_CSTAR 0xc0000083
#define MSR_IA32_SFMASK 0xc0000084

#define KERNEL_CODE_SEG 0x8ULL
#define KERNEL_DATA_SEG 0x10ULL
#define USER_DATA_SEG 0x18ULL
#define USER_CODE_SEG 0x20ULL

#define MSR_EFER_SCE (1<<0)

#define SYS_EXEC 0
#define SYS_EXIT 1
#define SYS_PRINT 2
#define SYS_GETTIME 3
#define SYS_SLEEP_MS 4
#define SYS_CLEAR_LINE 5
#define SYS_REBOOT 6

void syscalls_initialise();
void syscall_entry();

uint64_t syscall(uint64_t rdi, uint64_t rsi, uint64_t rdx, uint64_t rcx, uint64_t r8, uint64_t r9);

uint64_t sys_exec(const char* path, int argc, char** argv);
uint64_t sys_exit(uint64_t code);
uint64_t sys_print(uint64_t location, char* str);
uint64_t sys_gettime();
uint64_t sys_sleep_ms(uint64_t ms);
uint64_t sys_clear_line();
uint64_t sys_reboot();
