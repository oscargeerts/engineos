#include <stdlib.h>

#define PAGE_SIZE_4KB 0x1000
#define PAGE_SIZE_2MB 0x200000

void* malloc(size_t size) {
    size += sizeof(malloc_hdr_t);

    size_t page_size;
    if (size >= PAGE_SIZE_2MB/2) page_size = PAGE_SIZE_2MB;
    else page_size = PAGE_SIZE_4KB;

    size_t n = size / page_size + !!(size % page_size);

    __asm__ volatile(
        "mov rdi, %0;"
        "mov rsi, %1;"
        "mov eax, 11;"
        "syscall;"
        "mov [rax], %2;"
        "add rax, 0x8;"
        "ret;"
        :
        : "g"(n), "g"(page_size), "g"(n*page_size)
        : "rcx", "r11", "memory"
    );

    __builtin_unreachable();
}
