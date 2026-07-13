#include <stdarg.h>

#include <stdio.h>

int sscanf(const char* restrict str, const char* restrict format, ...) {
    va_list ap;
    va_start(ap, format);

    int ret = vsscanf(str, format, ap);

    va_end(ap);

    return ret;
}
