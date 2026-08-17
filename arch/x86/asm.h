#pragma once

#include <stddef.h>
#include <stdint.h>

#include "registers.h"

#define fence() __asm__ volatile("" ::: "memory");
#define spin_while(cond) while (cond) {__asm__ volatile ("pause" ::: "memory");}

static inline void outb(uint16_t port, uint8_t data) {
    __asm__ volatile("out dx, al" :: "d"(port), "a"(data));
}

static inline void outw(uint16_t port, uint16_t data) {
    __asm__ volatile("out dx, ax" :: "d"(port), "a"(data));
}

static inline void outd(uint16_t port, uint32_t data) {
    __asm__ volatile("out dx, eax" :: "d"(port), "a"(data));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t ret;
    __asm__ volatile("in al, dx" : "=a"(ret) : "d"(port));
    return ret;
}

static inline uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ volatile("in ax, dx" : "=a"(ret) : "d"(port));
    return ret;
}

static inline uint32_t ind(uint16_t port) {
    uint32_t ret;
    __asm__ volatile("in eax, dx" : "=a"(ret) : "d"(port));
    return ret;
}

static inline size_t MSR_read(uint32_t msr) {
    size_t hi, lo;
    __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return hi << 32 | lo;
}

static inline void MSR_write(uint32_t msr, size_t val) {
    uint32_t hi = val >> 32;
    uint32_t lo = val & 0xffffffff;
    __asm__ volatile("wrmsr" :: "a"(lo), "d"(hi), "c"(msr));
}

static inline size_t TSC_read() {
    size_t hi, lo;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return hi << 32 | lo;
}

static inline int cpuid(uint32_t* restrict eax, uint32_t* restrict ebx, uint32_t* restrict ecx, uint32_t* restrict edx) {
    __asm__ volatile(
        "cpuid"
        : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
        : "a"(*eax), "b"(*ebx), "c"(*ecx), "d"(*edx)
    );

    // Query failed if all registers are set to zero
    return (*eax || *ebx || *ecx || *edx);
}

static inline void write_gs_base(uint64_t val) {
    __asm__ volatile("wrgsbase %0" :: "r"(val));
}

static inline void write_kernel_gs_base(uint64_t val) {
    __asm__ volatile(
        "swapgs;"
        "wrgsbase %0;"
        "swapgs;"
        :: "r"(val)
    );
}

static inline void xsaves(void* buf) {
    __asm__ volatile("xsaves [%0]" :: "r"((uint64_t)buf), "a"(-1ul), "d"(-1ul) : "memory");
}

static inline void xrstors(void* buf) {
    __asm__ volatile("xrstors [%0]" :: "r"((uint64_t)buf), "a"(-1ul), "d"(-1ul));
}
