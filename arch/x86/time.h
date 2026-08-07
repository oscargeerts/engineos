#pragma once

#include <stddef.h>

#include "../../kernel/debug.h"

extern size_t TSC_base;
extern size_t TSC_frequency;

size_t system_clock_ms();

void sleep_ms(size_t ms);
void sleep_us(size_t us);
void sleep_ns(size_t ns);
