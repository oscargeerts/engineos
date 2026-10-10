#pragma once

#include <stddef.h>

#include "asm.h"

#include "../../kernel/kernel.h"
#include "../../kernel/macros.h"

#define S_TO_MS 1000
#define S_TO_US 1000000
#define S_TO_NS 1000000000

static inline size_t cycles_to_ms(size_t cycles) {
    return (cycles * S_TO_MS) / boot_info->TSC_frequency;
}

static inline size_t cycles_to_us(size_t cycles) {
    return (cycles * S_TO_US) / boot_info->TSC_frequency;
}

static inline size_t cycles_to_ns(size_t cycles) {
    return (cycles * S_TO_NS) / boot_info->TSC_frequency;
}

static inline size_t ms_to_cycles(size_t ms) {
    return ms * boot_info->TSC_frequency / S_TO_MS;
}

static inline size_t us_to_cycles(size_t us) {
    return us * boot_info->TSC_frequency / S_TO_US;
}

static inline size_t ns_to_cycles(size_t ns) {
    return ns * boot_info->TSC_frequency / S_TO_NS;
}

static inline size_t system_clock_ms() {
    return cycles_to_ms(TSC_read() - boot_info->TSC_base);
}

static inline size_t system_clock_us() {
    return cycles_to_us(TSC_read() - boot_info->TSC_base);
}

static inline size_t system_clock_ns() {
    return cycles_to_ns(TSC_read() - boot_info->TSC_base);
}

static inline void sleep_ms(size_t ms) {
    size_t start = TSC_read();
    size_t end = start + ms_to_cycles(ms);
    spin_while (TSC_read() < end);
}

static inline void sleep_us(size_t us) {
    size_t start = TSC_read();
    size_t end = start + us_to_cycles(us);
    spin_while (TSC_read() < end);
}

static inline void sleep_ns(size_t ns) {
    size_t start = TSC_read();
    size_t end = start + ns_to_cycles(ns);
    spin_while (TSC_read() < end);
}
