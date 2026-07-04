#include <string.h>

char* strncpy(char* restrict dst, const char* restrict src, size_t n) {
    for (size_t i = 0; src[i] && i < n; i++) {
        dst[i] = src[i];
    }
    return dst;
}
