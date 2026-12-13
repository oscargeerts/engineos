#include <stdio.h>

#include <engineos/syscalls.h>

int fclose(FILE* stream) {
    __asm__ volatile("syscall" :: "a"(SYS_FCLOSE), "D"(stream) : "rcx", "r11", "memory");
    return 0;
}
