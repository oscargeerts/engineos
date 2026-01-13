#pragma once
#include <stddef.h>
#include <stdint.h>
#include "kernel.h"

void* memset(void* s, uint8_t c, size_t n);
void* memcpy(void* dst, const void* src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);

void* get_paddress(void* laddress);
void map_laddress(void* paddress, void* laddress, unsigned int flags);
