#pragma once

#include <stdint.h>

#include <efi.h>

#define NUM_PRINT_CHARS 95

#define TTY_FONT_DATA_SIZE 0x55b98

#define TTY_PADDING 8
#define TTY_MAX_COLS 256
#define TTY_MAX_ROWS 64
#define TTY_CURSOR_HEIGHT 11

typedef struct {
    uint32_t* framebuffer;
    size_t xres;
    size_t yres;
    size_t stride;

    size_t tty_cols;
    size_t tty_rows;
} tty_video_mode_t;

typedef struct {
    uint32_t glyph_width;
    uint32_t glyph_height;
    uint32_t font_data[]; // sizeof(font_data) == glyph_width * glyph_height * PRINTABLE_CHARS * sizeof(uint32_t)
} font_t;

void tty_initialise(EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode, void* font_buf);

size_t tty_rows();
size_t tty_cols();

void tty_clear();
void tty_scroll();

void tty_putc_at_pos(char chr, uint32_t x, uint32_t y);

void tty_set_cursor_draw_pos(uint32_t x, uint32_t y);
void tty_toggle_cursor();
void tty_enable_cursor();
void tty_disable_cursor();

void __attribute__((naked)) memset_framebuffer_non_temporal(void*, uint8_t, size_t);
