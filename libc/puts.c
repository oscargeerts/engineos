#include <stdio.h>

int puts(const char* str) {
    static const char* newline_str = "\n";

    __asm__ volatile(
        "mov rsi, %0;"
        "mov eax, 2;"
        "syscall;"
        "mov rsi, %1;"
        "mov eax, 2;"
        "syscall;"
        :
        : "g"(str), "g"(newline_str)
        : "rcx", "r11" , "memory"
    );
    return 0;
}
