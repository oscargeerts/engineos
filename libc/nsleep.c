#include <stddef.h>

#include <engineos/time.h>

size_t nsleep(size_t) {
    __asm__ volatile("mov eax, 4; syscall" ::: "rcx", "r11");
    return 0;
}
