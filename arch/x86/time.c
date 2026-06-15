#include <stdint.h>

#include "time.h"

#include "asm.h"

#include "../../kernel/debug.h"

static size_t TSC_frequency();

volatile size_t boot_tsc;

static size_t TSC_frequency() {
#if QEMU
    return MSR_read(HV_X64_MSR_TSC_FREQUENCY);
#else
    uint32_t eax, ebx, ecx, edx;
    cpuid(CPUID_CLOCK_FREQUENCY, &eax, &ebx, &ecx, &edx);
    return (size_t)eax*1000000;
#endif
}

size_t system_clock_ms() {
    return ((TSC_read() - boot_tsc) * 1000) / TSC_frequency();
}

void sleep_ms(size_t ms) {
    size_t start = system_clock_ms();
    while (system_clock_ms() < start + ms) __asm__ volatile("pause":::"memory");
}
