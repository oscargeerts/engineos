#include <stdio.h>

#include <engineos/syscalls.h>

int main() {
    puts("Hello from test launcher!");

    static char* path = "/bin/test";
    static char* argv[] = {"/bin/test"};
    __asm__ volatile("syscall" :: "a"(SYS_EXEC), "D"(path), "S"(1), "d"(argv) : "rcx", "r11", "memory");

    puts("Test has returned correctly!");
}
