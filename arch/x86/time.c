#include <stddef.h>

#include "time.h"

#include "asm.h"

size_t TSC_base;
size_t TSC_frequency;

size_t system_clock_ms() {
    return ((TSC_read() - TSC_base) * 1000) / TSC_frequency;
}

size_t system_clock_us() {
    return ((TSC_read() - TSC_base) * 1000000) / TSC_frequency;
}

size_t system_clock_ns() {
    return ((TSC_read() - TSC_base) * 1000000000) / TSC_frequency;
}

void sleep_ms(size_t ms) {
    size_t start = TSC_read();
    size_t end = start + (ms * TSC_frequency) / 1000;
    spin_while(TSC_read() < end);
}

void sleep_us(size_t us) {
    size_t start = TSC_read();
    size_t end = start + (us * TSC_frequency) / 1000000;
    spin_while(TSC_read() < end);
}

void sleep_ns(size_t ns) {
    size_t start = TSC_read();
    size_t end = start + (ns * TSC_frequency) / 1000000000;
    spin_while(TSC_read() < end);
}
