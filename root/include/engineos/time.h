#pragma once

#include <stddef.h>
#include <stdint.h>

#define S_TO_MS 1000
#define S_TO_US 1000000
#define S_TO_NS 1000000000

#define TSC_base 0
#define TSC_frequency TSC_get_frequency()

typedef union {
    uint64_t raw;
    struct {
        uint32_t eax;
        uint32_t edx;
    };
} eax_edx_t;

size_t TSC_get_frequency();

static inline size_t rdtsc() {
    eax_edx_t ret;
    __asm__ volatile("rdtsc" : "=a"(ret.eax), "=d"(ret.edx));
    return ret.raw;
}

static inline size_t cycles_to_ms(size_t cycles) {
    return (cycles * S_TO_MS) / TSC_frequency;
}

static inline size_t cycles_to_us(size_t cycles) {
    return (cycles * S_TO_US) / TSC_frequency;
}

static inline size_t cycles_to_ns(size_t cycles) {
    return (cycles * S_TO_NS) / TSC_frequency;
}

static inline size_t ms_to_cycles(size_t ms) {
    return ms * TSC_frequency / S_TO_MS;
}

static inline size_t us_to_cycles(size_t us) {
    return us * TSC_frequency / S_TO_US;
}

static inline size_t ns_to_cycles(size_t ns) {
    return ns * TSC_frequency / S_TO_NS;
}

static inline size_t system_clock_ms() {
    return cycles_to_ms(rdtsc() - TSC_base);
}

static inline size_t system_clock_us() {
    return cycles_to_us(rdtsc() - TSC_base);
}

static inline size_t system_clock_ns() {
    return cycles_to_ns(rdtsc() - TSC_base);
}

static inline void sleep_ms(size_t ms) {
    size_t start = rdtsc();
    size_t end = start + ms_to_cycles(ms);
    while (rdtsc() < end);
}

static inline void sleep_us(size_t us) {
    size_t start = rdtsc();
    size_t end = start + us_to_cycles(us);
    while (rdtsc() < end);
}

static inline void sleep_ns(size_t ns) {
    size_t start = rdtsc();
    size_t end = start + ns_to_cycles(ns);
    while (rdtsc() < end);
}
