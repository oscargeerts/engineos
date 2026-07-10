#include <stdlib.h>

#define FRAME_SIZE 0x1000

static void free_pages(void* base, size_t n) {
    __asm__ volatile(
        "mov eax, 12;"
        "syscall;"
        :
        : "D"(base), "S"(n)
        : "rcx", "r11", "memory"
    );
}

void free(void* p) {
    if (p == NULL) return;

    malloc_hdr_t* base = (malloc_hdr_t*)p - 1;
    size_t n = base->alloc_size / FRAME_SIZE + !!(base->alloc_size % FRAME_SIZE);

    free_pages(base, n);
}
