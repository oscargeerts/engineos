#include <stdlib.h>

static void free_pages(void* base, size_t alloc_size) {
    __asm__ volatile(
        "mov eax, 12;"
        "syscall;"
        :
        : "D"(base), "S"(alloc_size)
        : "rcx", "r11", "memory"
    );
}

void free(void* p) {
    if (p == NULL) return;

    malloc_hdr_t* base = (malloc_hdr_t*)p - 1;

    free_pages(base, base->alloc_size);
}
