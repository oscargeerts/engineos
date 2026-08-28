#pragma once

#include <stddef.h>

#include "asm.h"

#include "../../kernel/macros.h"

extern size_t TSC_base;
extern size_t TSC_frequency;

static inline size_t duration_ms(size_t TSC_diff) {
    return (TSC_diff * 1000) / TSC_frequency;
}

static inline size_t duration_us(size_t TSC_diff) {
    return (TSC_diff * 1000000) / TSC_frequency;
}

static inline size_t duration_ns(size_t TSC_diff) {
    return (TSC_diff * 1000000000) / TSC_frequency;
}

static inline size_t system_clock_ms() {
    return duration_ms(TSC_read() - TSC_base);
}

static inline size_t system_clock_us() {
    return duration_us(TSC_read() - TSC_base);
}

static inline size_t system_clock_ns() {
    return duration_ns(TSC_read() - TSC_base);
}

static inline void sleep_ms(size_t ms) {
    size_t start = TSC_read();
    size_t end = start + (ms * TSC_frequency) / 1000;
    spin_while(TSC_read() < end);
}

static inline void sleep_us(size_t us) {
    size_t start = TSC_read();
    size_t end = start + (us * TSC_frequency) / 1000000;
    spin_while(TSC_read() < end);
}

static inline void sleep_ns(size_t ns) {
    size_t start = TSC_read();
    size_t end = start + (ns * TSC_frequency) / 1000000000;
    spin_while(TSC_read() < end);
}
