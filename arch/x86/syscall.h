#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../../drivers/ps2.h"

#define MSR_IA32_EFER 0xc0000080
#define MSR_IA32_STAR 0xc0000081
#define MSR_IA32_LSTAR 0xc0000082
#define MSR_IA32_CSTAR 0xc0000083
#define MSR_IA32_SFMASK 0xc0000084

#define SYS_EXEC 0
#define SYS_EXIT 1
#define SYS_PRINT 2
#define SYS_GETTIME 3
#define SYS_SLEEP_MS 4
#define SYS_CLEAR_LINE 5
#define SYS_REBOOT 6
#define SYS_MAP_KEYBOARD 7
#define SYS_UNMAP_KEYBOARD 8

#define DEVICE_ID_KEYBOARD 0
#define DEVICE_ID_DISPLAY 1

void syscalls_initialise();
void syscall_entry();

size_t syscall(size_t rdi, size_t rsi, size_t rdx, size_t rcx, size_t r8, size_t r9);

size_t sys_exec(const char* path, int argc, char** argv);
size_t sys_exit(size_t code);
size_t sys_print(size_t location, char* str);
size_t sys_gettime();
size_t sys_sleep_ms(size_t ms);
size_t sys_clear_line();
size_t sys_reboot();
size_t sys_map_device(size_t device_id);
size_t sys_unmap_device(size_t device_id, void** device);
