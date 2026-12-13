#include <engineos/cpuid.h>
#include <engineos/syscalls.h>
#include <engineos/time.h>

static size_t TSC_freq = 0;

size_t TSC_get_frequency() {
    if (TSC_freq == 0) {
        TSC_freq = cpuid(CPUID_CLOCK_FREQUENCY, 0, eax) * 1000000;

        // Try KVM frequency MSR if cpuid doesn't work
        if (TSC_freq == 0) TSC_freq = sc_rdmsr(MSR_HV_X64_TSC_FREQUENCY);
    }

    return TSC_freq;
}
