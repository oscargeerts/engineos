#pragma once

#include <stddef.h>

#define HV_X64_MSR_TSC_FREQUENCY 0x40000022
#define CPUID_CLOCK_FREQUENCY 0x16

extern volatile size_t boot_tsc;

size_t system_clock_ms();
void sleep_ms(size_t ms);
