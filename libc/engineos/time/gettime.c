#include <stddef.h>

#include <engineos/time.h>

size_t gettime() {
    size_t ret;
    __asm__ volatile(
        "mov eax, 3;"
        "syscall;"
        "mov %0, rax;"
        : "=g"(ret)
        :
        : "rcx", "r11"
    );
    return ret;
}
