#include <stdlib.h>

#define PAGE_SIZE_4KB 0x1000
#define PAGE_SIZE_2MB 0x200000

void* malloc(size_t size) {
    size += sizeof(malloc_hdr_t);

    size_t n = size / PAGE_SIZE_4KB + !!(size % PAGE_SIZE_4KB);

    __asm__ volatile(
        "mov rdi, %0;"
        "mov eax, 11;"
        "syscall;"
        "mov [rax], %1;"
        "add rax, 0x8;"
        "ret;"
        :
        : "g"(n), "g"(n*PAGE_SIZE_4KB)
        : "rcx", "r11", "memory"
    );

    __builtin_unreachable();
}
