#include <stdio.h>
#include <stdint.h>

int puts(const char* str) {
    __asm__ volatile(
        "mov rsi, %0;"
        "mov eax, 2;"
        "syscall"
        :
        : "g"(str)
        : "rcx", "r11" , "memory"
    );
    return 0;
}
