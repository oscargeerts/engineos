#include <stddef.h>
#include <stdint.h>

//x86_64-elf-gcc -ffreestanding -static -O3 -fPIE -nostdlib -masm=intel -o root/bin/test2 root/source/test2.c

void sys_exit(int code) {
    __asm__ volatile("mov eax, 1; syscall");
}

void puts(const char* str) {
    __asm__ volatile("push rax; push rsi; mov eax, 2; mov rsi, %0; syscall; pop rsi; pop rax" :: "m"(str) : "rcx", "r11" , "memory");
}

void _start() {
    puts("Hello from test launcher!\n");

    static char* path = "/bin/test";
    static char** argv = {NULL};
    __asm__ volatile(
        "push rax;"
        "push rdi;"
        "push rsi;"
        "xor eax, eax;"
        "mov rdi, %0;"
        "mov esi, 0;"
        "mov rdx, %1;"
        "syscall;"
        "pop rsi;"
        "pop rdi;"
        "pop rax"
        :
        : "m"(path), "m"(argv)
        : "memory"
    );

    puts("Test has returned correctly!\n");

    sys_exit(0);
    __builtin_unreachable();
}
