#include <stdint.h>

//x86_64-elf-gcc -ffreestanding -static -O3 -nostdlib -masm=intel -mno-red-zone -ggdb3 -o root/bin/wheel root/source/wheel.c

void sys_exit(int code) {
    __asm__ volatile("xor edi, edi; mov eax, 1; syscall" ::: "rcx", "r11");
}

void puts(char* str) {
    __asm__ volatile("push rsi; mov rsi, %0; mov eax, 2; syscall; pop rsi" :: "m"(str) : "rcx", "r11");
}

uint64_t __attribute__((naked)) gettime() {
    __asm__ volatile("mov eax, 3; syscall; ret" ::: "rcx", "r11");
}

void __attribute__((naked)) sleep_ms(uint64_t ms) {
    __asm__ volatile("mov eax, 4; syscall; ret" ::: "rcx", "r11");
}

void clear_line() {
    __asm__ volatile("mov eax, 5; syscall" ::: "rcx", "r11");
}

int main(int argc, char** argv) {
    if (argc == 1) return -1;

    uint64_t result = gettime() % (argc - 1);

    puts("Verifying integrity of wheel...");
    sleep_ms(1000);
    puts(" Confirmed.\nChecking rigging status...");
    sleep_ms(1000);
    puts(" Not rigged.\nPreparing wheel...\n");
    sleep_ms(1000);

    for (uint32_t i = 0; i < 2000; i++) {
        clear_line();
        puts(argv[1 + (i % (argc-1))]);
        sleep_ms(1);
    }
    for (uint32_t i = result; i <= 20 + result; i++) {
        clear_line();
        puts(argv[1 + (i % (argc-1))]);
        sleep_ms((i-result)*(i-result));
    }
    puts("\n");

    return 0;
}

void _start() {
    int argc;
    char** argv;
    __asm__ volatile("mov %0, edi; mov %1, rsi" :: "m"(argc), "m"(argv));

    sys_exit(main(argc, argv));
}
