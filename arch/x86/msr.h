#pragma once

#include <stdint.h>

uint64_t MSR_read(uint32_t msr);
void MSR_write(uint32_t msr, uint64_t val);
