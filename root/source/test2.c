#include <stddef.h>
#include <stdint.h>

//x86_64-elf-gcc -ffreestanding -static -O3 -fPIE -nostdlib -masm=intel -o root/bin/test2 root/source/test2.c

void sys_exit(int code) {
    __asm__ volatile("xor edi, edi; mov eax, 1; syscall");
}

void puts(const char* str) {
    __asm__ volatile("mov rsi, %0; mov eax, 2; syscall;" :: "m"(str) : "rcx", "r11" , "memory");
}

void _start() {
    puts("Hello from test launcher!\n");

    static char* path = "/bin/wheel";
    static char* argv[] = {"/bin/wheel", "oscar", "liam", "tyler"};
    __asm__ volatile(
        "mov rdi, %0;"
        "mov esi, 4;"
        "mov rdx, %1;"
        "xor eax, eax;"
        "syscall;"
        :
        : "r"(path), "r"(argv)
        : "rcx", "r11", "memory"
    );

    puts("Test has returned correctly!\n");

    sys_exit(0);
    __builtin_unreachable();
}
