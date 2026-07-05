#include <stdio.h>

int putchar(int c) {
    char str[2] = {c, '\0'};
    __asm__ volatile(
        "mov rsi, %0;"
        "mov eax, 2;"
        "syscall"
        :
        : "g"(str)
        : "rcx", "r11" , "memory"
    );
    return c;
}
