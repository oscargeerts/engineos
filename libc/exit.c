#include <stdlib.h>

__attribute__((noreturn, naked)) void exit(int) {
    __asm__ volatile(
        "mov eax, 1;"
        "syscall;"
    );
}
