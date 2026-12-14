#pragma once

#include <stddef.h>

#include <efi.h>

#define NUM_PRINT_CHARS 95

#define TTY_MAX_FONT_DATA_SIZE 0x100000

#define TTY_MAX_COLS 256
#define TTY_MAX_ROWS 64

#define TTY_NUM_DEVICE_SECTIONS 4

#define TTY_PADDING 8
#define TTY_CURSOR_HEIGHT 11

typedef struct {
    uint32_t glyph_width;
    uint32_t glyph_height;
    uint32_t font_data[]; // sizeof(font_data) == glyph_width * glyph_height * PRINTABLE_CHARS * sizeof(size_t)
} font_t;

typedef struct {
    size_t cols;
    size_t rows;
} tty_mode_t;

typedef struct {
    size_t x, y;
    bool lit;
} tty_cursor_t;

extern tty_mode_t tty_mode;

static inline int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

void tty_initialise();

void tty_clear();

void tty_scroll();

size_t tty_get_pos_fb_offset(size_t x, size_t y);

void tty_putc_at_pos(char chr, size_t x, size_t y);

void tty_set_cursor_draw_pos(size_t x, size_t y);
void tty_toggle_cursor();
void tty_enable_cursor();
void tty_disable_cursor();
