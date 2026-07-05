#include <stdio.h>

int snprintf(char* restrict str, size_t size, const char* restrict format, ...) {
    va_list args;
    va_start(args, format);

    int ret = vsnprintf(str, size, format, args);

    va_end(args);

    return ret;
}
