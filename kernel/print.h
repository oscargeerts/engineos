#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_KERNEL_PRINTF_LEN 0x1000

int is_printable_char(const char chr);

void kp_set_pos(uint32_t x, uint32_t y);

uint64_t kp_get_curr_idx();

void kp_putc(const char chr);
int kp_puts(const char* str);
int kp_printf(const char* fmt, ...);

int sputc(char* buf, const char chr);
int sputs(char* buf, const char* str);
int sprintf(char* buf, const char* fmt, ...);

int vsprintf(char* buf, const char* fmt, va_list args);
