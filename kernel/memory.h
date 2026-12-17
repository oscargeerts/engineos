#pragma once

#include <stddef.h>

void* memset(void* s, int c, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);

size_t strlen(const char* str);
size_t strnlen(const char* str, size_t n);
char* strcpy(char* restrict dst, const char* restrict src);
char* strncpy(char* restrict dst, const char* restrict src, size_t n);
char* strmove(char* restrict dst, const char* restrict src);
int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
char* strcat(char* restrict s1, const char* restrict s2);

void __attribute__((naked)) memset_nt(void*, int, size_t);
void __attribute__((naked)) memcpy_nt(void*, void*, size_t);

void* user_memset(void* s, int c, size_t n);
void* user_memcpy(void* restrict dst, const void* restrict src, size_t n);
void* user_strncpy(void* restrict dst, const void* restrict src, size_t n);
