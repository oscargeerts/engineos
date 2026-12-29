#include <stdio.h>

#include <engineos/syscalls.h>

int main() {
    puts("Hello from test 4!");

    __asm__ volatile("syscall" :: "a"(SYS_PARENT) : "rcx", "r11", "memory");

    puts("Test 4 done!");
}
