#pragma once

#include <stdint.h>

#define TTY_IS_GRAPHICAL() (tty_framebuffer != NULL && font->glyph_width != 0 && font->glyph_height != 0)

#define PRINTABLE_CHARS 95

#define TTY_FONT_DATA_SIZE 0x55b98

#define TTY_PADDING 8
#define TTY_COLS 163
#define TTY_ROWS 32
#define TTY_CURSOR_HEIGHT 11

#define VGA_VRAM ((uint16_t*)0xffffffff800b8000)
#define VGA_VRAM_END ((uint16_t*)0xffffffff800b8f9e)

#define VGA_COLS 80
#define VGA_ROWS 25
#define VGA_COLOUR 0x0f

#define VGA_INDEX_PORT 0x3d4
#define VGA_DATA_PORT 0x3d5

#define VGA_CURSOR_POS_LOW 0xf
#define VGA_CURSOR_POS_HIGH 0xe

typedef struct __attribute__((packed)) {
    uint32_t glyph_width;
    uint32_t glyph_height;
    uint32_t font_data[]; // sizeof(font_data) == glyph_width * glyph_height * PRINTABLE_CHARS * sizeof(uint32_t)
} font_t;

void tty_set_framebuffer(uint32_t* fb);

int tty_load_font(const char* font_path);

uint32_t tty_rows();
uint32_t tty_cols();

void tty_clear();
void tty_scroll();

void tty_putc_at_pos(char chr, uint32_t x, uint32_t y);

void tty_set_cursor_draw_pos(uint32_t x, uint32_t y);
void tty_toggle_cursor();
void tty_enable_cursor();
void tty_disable_cursor();
