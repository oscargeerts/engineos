#include <string.h>

char* strncpy(char* restrict dst, const char* restrict src, size_t n) {
    size_t i;
    for (i = 0; src[i] && i < n; i++) {
        dst[i] = src[i];
    }
    for (; i < n; i++) {
        dst[i] = '\0';
    }
    return dst;
}
