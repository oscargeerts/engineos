#pragma once

#include <stdbool.h>
#include <stddef.h>

#include <engineos/display.h>

#define TTY_PADDING 8
#define TTY_CURSOR_HEIGHT 11

static inline int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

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

typedef struct tty tty_t;
struct tty {
    const font_t* font;
    const tty_mode_t* mode;
    display_t* display;

    tty_cursor_t* cursor;

    char* frame_contents;

    void (*clear)(tty_t* this, uint32_t* fb);
    void (*scroll)(tty_t* this, uint32_t* fb);

    size_t (*get_pos_fb_offset)(tty_t* this, size_t x, size_t y);
    void (*putc_at_pos)(tty_t* this, uint32_t* fb, char chr, size_t x, size_t y);
    void (*set_cursor_draw_pos)(tty_t* this, size_t x, size_t y);
    
    void (*toggle_cursor)(tty_t* this, uint32_t* fb);
    void (*enable_cursor)(tty_t* this, uint32_t* fb);
    void (*disable_cursor)(tty_t* this, uint32_t* fb);
};

tty_t* map_tty(display_t* display);
void unmap_tty(tty_t* tty);
