#include <stdint.h>

#include <string.h>

#define PAGE_SIZE_4KB 0x1000

void* memcpy(void* restrict dst, const void* restrict src, size_t n) {
    if (src == dst) return dst;
    if (n == 0) return dst;

    if (n >= PAGE_SIZE_4KB) {
        __asm__ volatile(
            "mov rcx, rdx;"
            "rep movsb;"
        );
    } else {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)dst)[i] = ((uint8_t*)src)[i];
        }
    }

    return dst;
}
