#include <string.h>

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    __asm__ volatile(
        "rep movsb;"
        : "=D"(dst), "=S"(src), "=c"(n)
        : "0"(dst), "1"(src), "2"(n)
        : "memory"
    );

    return dst;
}
