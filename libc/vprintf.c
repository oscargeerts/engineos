#include <stdio.h>

#include <string.h>

int vprintf(const char* restrict format, va_list ap) {
    char buf[MAX_PRINTF_LEN];
    memset(buf, 0, MAX_PRINTF_LEN);

    int len = vsprintf(buf, format, ap);

    __asm__ volatile(
        "mov rsi, %0;"
        "mov eax, 2;"
        "syscall;"
        :
        : "g"(buf)
        : "rcx", "r11" , "memory"
    );

    return len;
}
