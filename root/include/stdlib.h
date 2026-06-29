#pragma once

#include <stddef.h>

__attribute__((noreturn)) void exit(int status);
__attribute__((noreturn)) void abort();

void free(void* p);
void* malloc(size_t size);
void* calloc(size_t n, size_t size);

int atexit(void (*func)());

int atoi(const char* nptr);

char* getenv(const char* name);

int abs(int j);
