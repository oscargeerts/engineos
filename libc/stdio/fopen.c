#include <stdio.h>

FILE* fopen(const char* restrict filename, const char* restrict mode) {
    // Ignore 'mode' for now
    (void)mode;

    FILE* ret;
    __asm__ volatile(
        "mov rdi, %1;"
        "mov eax, 9;"
        "syscall;"
        "mov %0, rax;"
        : "=g"(ret)
        : "g"(filename)
        : "rcx", "r11", "memory"
    );

    return ret;
}
