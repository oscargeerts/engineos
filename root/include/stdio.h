#pragma once

#include <stddef.h>
#include <stdarg.h>

#define SEEK_SET 0

typedef struct _IO_FILE FILE;

extern FILE* stderr;
#define stderr stderr

FILE* fopen(const char* restrict filename, const char* restrict mode);
size_t fread(void* restrict ptr, size_t size, size_t nitems, FILE* restrict stream);
size_t fwrite(const void* restrict ptr, size_t size, size_t nitems, FILE* restrict stream);
int fclose(FILE* stream);

int fseek(FILE* stream, long offset, int whence);
long ftell(FILE* stream);
int feof(FILE* stream);

FILE* fdopen(int fd, const char* mode);

void setbuf(FILE* restrict stream, char* restrict buf);

int fflush(FILE* stream);
int fprintf(FILE* restrict stream, const char* restrict fmt, ...);
int sprintf(char* restrict buf, const char* restrict fmt, ...);
int vfprintf(FILE* restrict stream, const char* restrict fmt, va_list args);
