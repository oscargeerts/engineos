#pragma once

#include <stddef.h>

extern size_t TSC_base;
extern size_t TSC_frequency;

size_t system_clock_ms();
size_t system_clock_us();
size_t system_clock_ns();

void sleep_ms(size_t ms);
void sleep_us(size_t us);
void sleep_ns(size_t ns);
