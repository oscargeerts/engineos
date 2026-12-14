#include <stdbool.h>
#include <stdint.h>

#include "tty.h"
#include "debug.h"
#include "display.h"
#include "kernel.h"
#include "macros.h"
#include "memory.h"
#include "panic.h"

#include "../arch/x86/asm.h"

tty_mode_t tty_mode;
static tty_cursor_t tty_cursor;
static char frame_contents[TTY_MAX_COLS * TTY_MAX_ROWS];

const char font_buf[] = {
#embed "../root/font/inconsolata.bin"
};
const font_t* const font = (font_t*)font_buf;

void tty_initialise() {
    tty_mode = (tty_mode_t){
        .cols = (boot_info->gop_mode->Info->HorizontalResolution - 2*TTY_PADDING) / font->glyph_width,
        .rows = (boot_info->gop_mode->Info->VerticalResolution - 2*TTY_PADDING) / font->glyph_height,
    };

    kernel_log("TTY: Initialised with dimensions %dx%d characters (Font size %dx%d px)",
            tty_mode.cols, tty_mode.rows, font->glyph_width, font->glyph_height);
}

void tty_clear() {
    display.fb_memset_non_temporal(framebuffer, 0, *display.framebuffer_size);
    memset(frame_contents, 0, tty_mode.cols*tty_mode.rows);
}

void tty_scroll() {
    char* new_frame_contents = frame_contents + tty_mode.cols;

    // memmove() can't be used here; reading from framebuffer is extremely slow.
    for (size_t i = 0; i < tty_mode.rows; i++) {
        for (size_t j = 0; j < tty_mode.cols; j++) {
            if (new_frame_contents[tty_mode.cols * i + j] == '\0') new_frame_contents[tty_mode.cols * i + j] = ' ';
            tty_putc_at_pos(new_frame_contents[tty_mode.cols * i + j], j, i);
        }
    }
}

size_t tty_get_pos_fb_offset(size_t x, size_t y) {
    size_t px = TTY_PADDING + x * font->glyph_width;
    size_t py = TTY_PADDING + y * font->glyph_height;

    return display.video_mode->stride*py + px;
}

void tty_putc_at_pos(char chr, size_t x, size_t y) {
    if (!is_printable_char(chr)) return;

    if (frame_contents[y * tty_mode.cols + x] == chr) return;
    frame_contents[y * tty_mode.cols + x] = chr;

    size_t fb_offset = tty_get_pos_fb_offset(x, y);
    size_t font_offset = (chr-32) * font->glyph_width;
    size_t font_image_width = NUM_PRINT_CHARS * font->glyph_width;

    for (size_t i = 0; i < font->glyph_height; i++) {
        for (size_t j = 0; j < font->glyph_width; j++) {
            uint32_t* addr = &framebuffer[fb_offset + display.video_mode->stride * i + j];
            uint32_t pixel = font->font_data[font_image_width * i + font_offset + j];
            movnti(addr, pixel);
        }
    }
}

void tty_set_cursor_draw_pos(size_t x, size_t y) {
    tty_cursor.x = x;
    tty_cursor.y = y;
}

void tty_toggle_cursor() {
    uint64_t fb_offset = tty_get_pos_fb_offset(tty_cursor.x, tty_cursor.y);

    for (size_t i = font->glyph_height - TTY_CURSOR_HEIGHT; i < font->glyph_height; i++) {
        for (size_t j = 0; j < font->glyph_width; j++) {
            uint32_t* addr = &framebuffer[display.video_mode->stride * i + fb_offset + j];
            uint32_t pixel = ~framebuffer[display.video_mode->stride * i + fb_offset + j];
            movnti(addr, pixel);
        }
    }

    tty_cursor.lit ^= 1;
}

void tty_enable_cursor() {
    if (!tty_cursor.lit) tty_toggle_cursor();
}

void tty_disable_cursor() {
    if (tty_cursor.lit) tty_toggle_cursor();
}
