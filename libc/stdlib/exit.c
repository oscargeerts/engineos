#include <stdlib.h>

#include <engineos/syscalls.h>

__attribute__((noreturn, naked)) void exit(int) {
    __asm__ volatile("syscall" :: "a"(SYS_EXIT));
}
