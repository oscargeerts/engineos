#include <stdint.h>

#include "time.h"

#include "asm.h"

size_t TSC_base;
size_t TSC_frequency;

size_t system_clock_ms() {
    return ((TSC_read() - TSC_base) * 1000) / TSC_frequency;
}

void sleep_ms(size_t ms) {
    size_t start = system_clock_ms();
    while (system_clock_ms() < start + ms) __asm__ volatile("pause" ::: "memory");
}
