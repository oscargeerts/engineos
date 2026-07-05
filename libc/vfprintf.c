#include <stdio.h>

int vfprintf(FILE* restrict stream, const char* restrict format, va_list ap) {
    // Placeholder; ignore 'stream' for now
    (void)stream;

    return vprintf(format, ap);
}
