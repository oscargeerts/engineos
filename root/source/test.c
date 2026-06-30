// x86_64-engineos-gcc -masm=intel -o root/bin/test root/source/test.c

int main() {
    const char* str = "Hello from Userspace!\n";
    __asm__ volatile("mov rsi, %0; mov eax, 2; syscall" :: "m"(str) : "rcx", "r11");
}
