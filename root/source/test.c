#include <stdint.h>

//x86_64-elf-gcc -ffreestanding -static -O3 -fPIE -nostdlib -masm=intel -o root/bin/test root/source/test.c

void _start() {
    const char* str = "Hello from Userspace!";
    __asm__ volatile("mov rsi, %0; syscall"::"m"(str));
    __asm__ volatile("mov eax, 1; syscall");
    __builtin_unreachable();
}
