#include <stdio.h>

int main() {
    puts("Hello from test launcher!\n");

    static char* path = "/bin/test";
    static char* argv[] = {"/bin/test"};
    __asm__ volatile(
        "mov rdi, %0;"
        "mov esi, 1;"
        "mov rdx, %1;"
        "xor eax, eax;"
        "syscall;"
        :
        : "r"(path), "r"(argv)
        : "rcx", "r11", "memory"
    );

    puts("Test has returned correctly!\n");
}
