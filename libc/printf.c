#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

#include <stdio.h>
#include <string.h>

int printf(const char* restrict fmt, ...) {
    va_list args;
    va_start(args, fmt);

    char buf[MAX_PRINTF_LEN];
    memset(buf, 0, MAX_PRINTF_LEN);

    int len = vsprintf(buf, fmt, args);
    puts(buf);

    return len;
}

int sprintf(char* buf, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    return vsprintf(buf, fmt, args);
}
