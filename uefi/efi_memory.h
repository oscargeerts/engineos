#pragma once

#include <stddef.h>

void* memset(void* s, int c, size_t n);
void* memmove(void* dst, const void* src, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);
