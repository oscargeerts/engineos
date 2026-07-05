#include <stddef.h>

#include "time.h"

#include "asm.h"

size_t TSC_base;
size_t TSC_frequency;

size_t system_clock_ms() {
    return ((TSC_read() - TSC_base) * 1000) / TSC_frequency;
}

void sleep_ms(size_t ms) {
    sleep_ns(ms*1000000);
}

void sleep_ns(size_t ns) {
    size_t start = TSC_read();
    size_t end = start + (ns * TSC_frequency) / 1000000000;
    while (TSC_read() < end) __asm__ volatile("pause" ::: "memory");
}
