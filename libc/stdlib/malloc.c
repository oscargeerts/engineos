#include <stdlib.h>

#define FRAME_SIZE 0x1000

static malloc_hdr_t* alloc_pages(size_t n) {
    malloc_hdr_t* ret;

    __asm__ volatile(
        "mov eax, 11;"
        "syscall;"
        : "=a"(ret)
        : "D"(n)
        : "rcx", "r11", "memory"
    );

    return ret;
}

void* malloc(size_t size) {
    size += sizeof(malloc_hdr_t);

    size_t n = size / FRAME_SIZE + !!(size % FRAME_SIZE);

    malloc_hdr_t* ret = alloc_pages(n);
    ret->alloc_size = n*FRAME_SIZE;
    return ret + 1;
}
