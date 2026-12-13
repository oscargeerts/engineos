#pragma once

#include <stdint.h>

#define CPUID_CLOCK_FREQUENCY 0x16

#define cpuid(leaf, subleaf, reg) ({ \
    uint32_t eax = leaf, ebx = 0, ecx = subleaf, edx = 0; \
    cpuid_raw(&eax, &ebx, &ecx, &edx); \
    reg; \
})

static inline int cpuid_raw(uint32_t* restrict eax, uint32_t* restrict ebx, uint32_t* restrict ecx, uint32_t* restrict edx) {
    __asm__ volatile(
        "cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(*eax), "b"(*ebx), "c"(*ecx), "d"(*edx)
    );

    // Query failed if all registers are set to zero
    return (*eax || *ebx || *ecx || *edx);
}
