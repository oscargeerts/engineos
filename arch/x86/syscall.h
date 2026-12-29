#pragma once

#include <stddef.h>

#include <engineos/syscalls.h>

#include "../../fs/ext4.h"

void syscall_entry();

size_t syscall(size_t rdi, size_t rsi, size_t rdx, size_t rcx, size_t r8, size_t r9);

size_t sys_exec(const char* path, int argc, char** argv);
size_t sys_exit(size_t code);
size_t sys_print(size_t location, char* str);
size_t sys_reboot();
size_t sys_map_device(size_t device_id, void* args);
size_t sys_unmap_device(size_t device_id, void** device);
size_t sys_fopen(const char* path);
size_t sys_fclose(FILE* file);
size_t sys_alloc_pages(size_t n);
size_t sys_free_pages(void* base, size_t alloc_size);
size_t sys_rdmsr(uint32_t msr);

size_t sys_switch_to_parent();
size_t sys_switch_to_child();
size_t sys_debug(char* str, size_t n);
