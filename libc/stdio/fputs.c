#include <stdio.h>

int fputs(const char* restrict s, FILE* restrict stream) {
    // Placeholder; ignore 'stream' for now
    (void)stream;

    return puts(s);
}
