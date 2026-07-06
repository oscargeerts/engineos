#include <stdlib.h>

#include <string.h>

void* calloc(size_t, size_t) {
    void* ret;
    __asm__ volatile(
        "imul rdi, rsi;"
        "push rdi;"
        "call malloc;"

        "pop rdx;"
        "push rax;"
        "mov rdi, rax;"
        "xor esi, esi;"
        "call memset;"
        "pop rax;"

        "mov %0, rax;"
        : "=g"(ret)
    );
    return ret;
}
