#include <stdint.h>

//x86_64-elf-gcc -ffreestanding -static -O3 -nostdlib -masm=intel -mno-red-zone -ggdb3 -o root/bin/wheel root/source/wheel.c

void sys_exit(int code) {
    __asm__ volatile("mov eax, 1; syscall");
}

void puts(char* str) {
    __asm__ volatile("push rax; push rsi; mov eax, 2; mov rsi, %0; syscall; pop rsi; pop rax" :: "m"(str) : "rcx", "r11");
}

uint64_t gettime() {
    uint64_t ret;
    __asm__ volatile("push rax; mov eax, 3; syscall; mov %0, rax; pop rax" : "=m"(ret) :: "rcx", "r11");
    return ret;
}

void sleep_ms(uint64_t ms) {
    __asm__ volatile("push rax; push rdi; mov eax, 4; mov rdi, %0; syscall; pop rdi; pop rax" :: "m"(ms) : "rcx", "r11");
}

void clear_line() {
    __asm__ volatile("push rax; mov eax, 5; syscall; pop rax" ::: "rcx", "r11");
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
