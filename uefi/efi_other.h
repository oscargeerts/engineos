#pragma once

#include <stddef.h>

#define MSR_IA32_PAT 0x277

#define XCR0 0

#define HV_X64_MSR_TSC_FREQUENCY 0x40000022
#define CPUID_CLOCK_FREQUENCY 0x16

void efi_set_control_registers();

size_t TSC_get_frequency();

void efi_disable_lapic_interrupts();
