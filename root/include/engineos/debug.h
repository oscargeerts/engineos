#pragma once

#include <stddef.h>

#define kernel_log(fmt, ...) dprintf(fmt __VA_OPT__(,) __VA_ARGS__)

void sc_debug(char* str, size_t len);
int dprintf(const char* fmt, ...);
