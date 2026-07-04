#pragma once

#include <stddef.h>
#include <stdarg.h>

#define MAX_PRINTF_LEN 4096
#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define SEEK_SET 0

typedef struct _IO_FILE FILE;

extern FILE* stdout;
#define stdout stdout

extern FILE* stderr;
#define stderr stderr

int fputc(int c, FILE* stream);
int putc(int c, FILE* stream);
int putchar(int c);

int sputc(char* buf, const char chr);
int sputs(char* buf, const char* str);
int puts(const char* s);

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
int printf(const char* restrict fmt, ...);
int fprintf(FILE* restrict stream, const char* restrict fmt, ...);
int sprintf(char* restrict buf, const char* restrict fmt, ...);
int vfprintf(FILE* restrict stream, const char* restrict fmt, va_list args);
int vsprintf(char* buf, const char* fmt, va_list args);

int snprintf(char* restrict str, size_t size, const char* restrict format, ...);
int vsnprintf(char* restrict str, size_t size, const char* restrict format, va_list ap);
