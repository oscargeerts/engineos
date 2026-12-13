#include <stdio.h>

#include <engineos/syscalls.h>

FILE* fopen(const char* restrict filename, const char* restrict mode) {
    // Ignore 'mode' for now
    (void)mode;

    FILE* ret;
    __asm__ volatile("syscall" : "=a"(ret) : "a"(SYS_FOPEN), "D"(filename) : "rcx", "r11", "memory");

    return ret;
}
