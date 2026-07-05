#pragma once

#include <stddef.h>

__attribute__((noreturn)) void exit(int status);
__attribute__((noreturn)) void abort();

void free(void* p);
void* malloc(size_t size);
void* calloc(size_t n, size_t size);
void* realloc(void* p, size_t size);

int atexit(void (*func)());

int atoi(const char* nptr);
double atof(const char* nptr);

int system(const char* command);

char* getenv(const char* name);

int abs(int j);
