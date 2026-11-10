#pragma once

#include <stddef.h>

#define CPUID_CLOCK_FREQUENCY 0x16

void efi_set_control_registers();

size_t TSC_get_frequency();

void efi_disable_lapic_interrupts();
