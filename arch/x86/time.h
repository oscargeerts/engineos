#pragma once

#include <stddef.h>

#include "../../kernel/debug.h"

#define spin_while_timeout(cond, timeout_ms) do { \
    size_t _start_time = system_clock_ms(), _cond; \
    spin_while((_cond = (cond)) && (system_clock_ms() - _start_time < timeout_ms)); \
    if (_cond) kernel_log("Error: " #cond " timed out after %d ms.", timeout_ms); \
} while (0)

#define benchmark(exp) do { \
    size_t _start = system_clock_ms(); \
    exp; \
    size_t _end = system_clock_ms(); \
    kernel_log("%d", _end - _start); \
} while (0)

extern size_t TSC_base;
extern size_t TSC_frequency;

size_t system_clock_ms();

void sleep_ms(size_t ms);
void sleep_us(size_t us);
void sleep_ns(size_t ns);
