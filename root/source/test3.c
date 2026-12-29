#include <stdio.h>

#include <engineos/syscalls.h>

int main() {
    puts("Hello from test 3!");

    static char* path = "/bin/test4";
    static char* argv[] = {"/bin/test4"};
    __asm__ volatile("syscall" :: "a"(SYS_EXEC), "D"(path), "S"(1), "d"(argv) : "rcx", "r11", "memory");

    puts("Context back to test 3!");

    __asm__ volatile("syscall" :: "a"(SYS_CHILD) : "rcx", "r11", "memory");

    puts("Test 3 done!");
}
