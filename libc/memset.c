#include <stdint.h>

#include <string.h>

#define PAGE_SIZE_4KB 0x1000

void* memset(void* s, int c, size_t n){
    if (n >= PAGE_SIZE_4KB) {
        __asm__ volatile(
            "rep stosb;"
            : "=D"(s), "=c"(n)
            : "0"(s), "a"(c), "1"(n)
            : "memory"
        );
    } else {
        for (size_t i = 0; i < n; i++) {
            ((uint8_t*)s)[i] = c;
        }
    }

    return s;
}
