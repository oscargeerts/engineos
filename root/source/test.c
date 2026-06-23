#include <stdint.h>

//x86_64-elf-gcc -ffreestanding -static -O3 -fPIE -nostdlib -masm=intel -o root/bin/test root/source/test.c

void _start() {
    const char* str = "Hello from Userspace!\n";
    __asm__ volatile("mov rsi, %0; mov eax, 2; syscall" :: "m"(str) : "rcx", "r11");

    __asm__ volatile("xor edi, edi; mov eax, 1; syscall");
    __builtin_unreachable();
}
