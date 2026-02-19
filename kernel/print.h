#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#define KP_FONT_DATA_SIZE 0x55b98

#define KP_PADDING 8
#define KP_COLS 163
#define KP_ROWS 32

#define PRINTABLE_CHARS 95

#define U64_MAX_HEX_DIGITS 18
#define U64_MAX_DECIMAL_DIGITS 20

#define MAX_PRINTF_LEN 0x1000

#define QEMU_STDOUT_PORT 0xe9

typedef struct __attribute__((packed)) {
    uint32_t glyph_width;
    uint32_t glyph_height;
    uint32_t font_data[]; // sizeof(font_data) == glyph_width * glyph_height * PRINTABLE_CHARS * sizeof(uint32_t)
} font_t;

void kp_load_font(const char* font_path);

void draw_font_image();

int is_printable_char(char chr);

uint64_t kp_get_position_fb_offset(uint32_t x, uint32_t y);
void kp_clear();
void kp_set_pos(uint32_t x, uint32_t y);
void kp_scroll();

uint64_t kp_get_curr_idx();

void kp_newline();
void kp_tab();
void kp_carriage_return();
void kp_backspace();
void kp_putc_at_pos(char chr, uint32_t x, uint32_t y);
void kp_putc(char chr);
int kp_puts(char* str);
void kp_print_hex(uint64_t n);
int kp_printf(const char* fmt, ...);

int sputc(char* buf, char chr);
int sputs(char* buf, const char* str);
int sprint_hex(char* buf, uint64_t n);
int sprint_decimal(char* buf, int64_t n);
int sprintf(char* buf, const char* fmt, ...);

int vsprintf(char* buf, const char* fmt, va_list args);

void kernel_log(const char* fmt, ...);
