#include <stdio.h>

int fclose(FILE* stream) {
    __asm__ volatile(
        "mov rdi, %0;"
        "mov eax, 10;"
        "syscall;"
        :
        : "g"(stream)
        : "rcx", "r11", "memory"
    );

    return 0;
}
