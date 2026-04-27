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

typedef struct __attribute__((packed)) {
    uint32_t glyph_width;
    uint32_t glyph_height;
    uint32_t font_data[]; // sizeof(font_data) == glyph_width * glyph_height * PRINTABLE_CHARS * sizeof(uint32_t)
} font_t;

int kp_load_font(const char* font_path);

void draw_font_image();

int is_printable_char(char chr);

uint64_t kp_get_position_fb_offset(uint32_t x, uint32_t y);

void kp_clear();
void kp_set_pos(uint32_t x, uint32_t y);
void kp_scroll();

uint64_t kp_get_curr_idx();

void kp_putc_at_pos(char chr, uint32_t x, uint32_t y);
void kp_putc(char chr);
int kp_puts(char* str);
int kp_printf(const char* fmt, ...);

int sputc(char* buf, char chr);
int sputs(char* buf, const char* str);
int sprintf(char* buf, const char* fmt, ...);

int vsprintf(char* buf, const char* fmt, va_list args);
