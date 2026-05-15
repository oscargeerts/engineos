#include <stdint.h>

#include "msr.h"

uint64_t MSR_read(uint32_t msr) {
    uint64_t hi, lo;

    __asm__ volatile(
        "rdmsr;"
        "shl rdx, 32;"
        "or rax, rdx;"
        : "=a"(lo), "=d"(hi)
        : "c"(msr)
    );

    return lo;
}

void MSR_write(uint32_t msr, uint64_t val) {
    uint32_t hi = val >> 32;
    uint32_t lo = val & 0xffffffff;
    __asm__ volatile("wrmsr" :: "a"(lo), "d"(hi), "c"(msr));
}
