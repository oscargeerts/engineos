#include <stdint.h>

//x86_64-elf-gcc -ffreestanding -static -O3 -fPIE -nostdlib -masm=intel -o root/bin/test root/source/test.c

void _start() {
    const char* str = "Hello from Userspace!\n";
    __asm__ volatile("mov eax, 2; mov rsi, %0; syscall"::"m"(str));

    const char* str2 = "bruh\n";
    __asm__ volatile("mov eax, 2; mov rsi, %0; syscall"::"m"(str2));

    __asm__ volatile("mov eax, 1; xor edi, edi; syscall");
    __builtin_unreachable();
}
