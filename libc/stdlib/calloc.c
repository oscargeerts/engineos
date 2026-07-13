#include <stdlib.h>

#include <string.h>

void* calloc(size_t n, size_t size) {
    void* ret;
    __asm__ volatile (
        "imul rdi, rsi;"
        "push rdi;"
        "call malloc;"

        "pop rdx;"
        "push rax;"
        "mov rdi, rax;"
        "xor esi, esi;"
        "call memset;"
        "pop rax;"
        : "=a"(ret)
        : "D"(n), "S"(size)
    );
    return ret;
}
