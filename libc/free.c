#include <stdlib.h>

void free(void* p) {
    if (p == NULL) return;

    malloc_hdr_t* base = (malloc_hdr_t*)p - 1;

    __asm__ volatile(
        "mov rdi, %0;"
        "mov rsi, %1;"
        "mov eax, 12;"
        "syscall;"
        :
        : "r"(base), "r"(base->alloc_size)
        : "rcx", "r11", "memory"
    );
}
