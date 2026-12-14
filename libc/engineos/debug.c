#include <stdarg.h>
#include <stdio.h>

#include <engineos/debug.h>
#include <engineos/syscalls.h>

void sc_debug(char* str, size_t len) {
    __asm__ volatile("mov rax, %0; syscall" :: "i"(SYS_DEBUG), "D"(str), "S"(len) : "rcx", "r11");
}

int dprintf(const char* restrict format, ...) {
    static char buf[4096];

    va_list ap;
    va_start(ap, format);

    int len = vsprintf(buf, format, ap);
    sc_debug(buf, len);

    va_end(ap);

    return len;
}
