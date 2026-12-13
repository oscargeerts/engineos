#include <stddef.h>
#include <stdint.h>

#include <engineos/syscalls.h>

size_t sc_rdmsr(uint32_t msr) {
    size_t ret;
    __asm__ volatile("mov eax, %1; syscall" : "=a"(ret) : "i"(SYS_RDMSR), "D"(msr) : "rcx", "r11");
    return ret;
}
