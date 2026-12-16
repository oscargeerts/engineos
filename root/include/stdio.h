#pragma once

#include <stddef.h>
#include <stdarg.h>

#define MAX_PRINTF_LEN 0x1000ull
#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

typedef struct {
    void* buf;
    size_t pages;

    size_t size;
    long curr_pos;

    char eof;
} FILE;

extern FILE* stdout;
extern FILE* stderr;

int fputc(int c, FILE* stream);
int putc(int c, FILE* stream);
int putchar(int c);

int sputc(char* buf, const char chr);
int sputs(char* buf, const char* str);
int puts(const char* s);
int fputs(const char* restrict s, FILE* restrict stream);

FILE* fopen(const char* restrict filename, const char* restrict mode);
size_t fread(void* restrict ptr, size_t size, size_t n, FILE* restrict stream);
size_t fwrite(const void* restrict ptr, size_t size, size_t n, FILE* restrict stream);
int fclose(FILE* stream);

int fseek(FILE* stream, long offset, int whence);
long ftell(FILE* stream);
int feof(FILE* stream);

FILE* fdopen(int fd, const char* mode);

int remove(const char* path);
int rename(const char* old, const char* new);

void setbuf(FILE* restrict stream, char* restrict buf);

int fflush(FILE* stream);
int printf(const char* restrict format, ...);
int fprintf(FILE* restrict stream, const char* restrict format, ...);
int sprintf(char* restrict str, const char* restrict format, ...);
int vprintf(const char* restrict format, va_list ap);
int vfprintf(FILE* restrict stream, const char* restrict format, va_list ap);
int vsprintf(char* str, const char* format, va_list ap);

int snprintf(char* restrict str, size_t size, const char* restrict format, ...);
int vsnprintf(char* restrict str, size_t size, const char* restrict format, va_list ap);

int sscanf(const char* restrict str, const char* restrict format, ...);
int vsscanf(const char* restrict str, const char* restrict format, va_list ap);
