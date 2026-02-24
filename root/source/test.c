#include <stdint.h>

void _start(uint32_t* fb) {
    //for (int i = 0; i < 3440*1440; i++) {
    //    fb[i] = i;
    //}
    const char* str = "Hello from Userspace!";
    __asm__ volatile("mov %0, %%rsi; syscall"::"m"(str));
    __builtin_unreachable();
}
