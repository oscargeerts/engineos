#include <stddef.h>
#include <stdint.h>

#include "efi_memory.h"

void* memset(void* s, int c, size_t n){
    __asm__ volatile(
        "rep stosb;"
        : "=D"(s), "=c"(n)
        : "0"(s), "a"(c), "1"(n)
        : "memory"
    );

    return s;
}

void* memmove(void* dst, const void* src, size_t n) {
    if ((size_t)src > (size_t)dst) {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    } else {
        for (size_t i = n; i > 0; i--) {
            ((uint8_t*)dst)[i-1] = ((uint8_t*)src)[i-1];
        }
    }

    return dst;
}

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    __asm__ volatile(
        "rep movsb;"
        : "=D"(dst), "=S"(src), "=c"(n)
        : "0"(dst), "1"(src), "2"(n)
        : "memory"
    );

    return dst;
}
