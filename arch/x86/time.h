#pragma once

#include <stddef.h>

extern size_t tsc_base;
extern size_t tsc_frequency;

size_t system_clock_ms();
void sleep_ms(size_t ms);
