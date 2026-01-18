#pragma once
#include <stddef.h>
#include <stdint.h>
#include "kernel.h"

#define COLS 80
#define ROWS 25

#define KP_PADDING 8
#define KP_COLS 161
#define KP_ROWS 32

#define PRINTABLE_CHARS 95

extern uint32_t* framebuffer;

typedef struct __attribute((packed)) {
    uint32_t glyph_width;
    uint32_t glyph_height;
    uint32_t font_data[]; // sizeof(font_data) == glyph_width * glyph_height * PRINTABLE_CHARS * sizeof(uint32_t)aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
} font_t;

uint16_t get_position();
int set_position(uint8_t x, uint8_t y);
void set_colour(uint8_t colour);
void tclear();
void tscroll();
void tnewline();
int tputs(char* str);
void tprint_hex(uint64_t n);

void print_font_data();
void draw_font_image();

int is_printable_char(char chr);

uint64_t kp_get_position_fb_offset(uint32_t x, uint32_t y);
void kp_clear();
void kp_scroll();
void kp_newline();
void kp_putc_at_pos(char chr, uint32_t x, uint32_t y);
int kp_puts(char* str);
void kp_print_hex(uint64_t n);
int kp_printf(char* fmt, ...);
