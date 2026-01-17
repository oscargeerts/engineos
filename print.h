#pragma once
#include <stddef.h>
#include <stdint.h>
#include "kernel.h"

#define COLS 80
#define ROWS 25

#define PRINTABLE_CHARS 95

typedef struct __attribute((packed)) {
    uint32_t glyph_width;
    uint32_t glyph_height;
    uint32_t font_data[]; // sizeof(font_data) == glyph_width * glyph_height * PRINTABLE_CHARS * sizeof(uint32_t)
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
void draw_font_image(uint32_t* framebuffer);
