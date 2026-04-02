#pragma once

#include <stddef.h>
#include <stdint.h>

void* memset(void* s, uint8_t c, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);

int strlen(const char* str);
char* strcpy(char* restrict dst, const char* restrict src);
char* strmove(char* restrict dst, const char* restrict src);
int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
char* strcat(char* restrict s1, char* restrict s2);
