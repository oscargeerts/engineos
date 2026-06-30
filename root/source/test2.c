#include <stddef.h>
#include <stdint.h>

// x86_64-engineos-gcc -masm=intel -o root/bin/test2 root/source/test2.c

void sys_exit(int code) {
    __asm__ volatile("xor edi, edi; mov eax, 1; syscall");
}

int puts(const char* str) {
    __asm__ volatile("mov rsi, rdi; mov eax, 2; syscall" ::: "rcx", "r11" , "memory");
    return 0;
}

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
