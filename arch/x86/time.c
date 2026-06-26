#include <stdint.h>

#include "time.h"

#include "asm.h"

size_t tsc_base;
size_t tsc_frequency;

size_t system_clock_ms() {
    return ((TSC_read() - tsc_base) * 1000) / tsc_frequency;
}

void sleep_ms(size_t ms) {
    size_t start = system_clock_ms();
    while (system_clock_ms() < start + ms) __asm__ volatile("pause" ::: "memory");
}
