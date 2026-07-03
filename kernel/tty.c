#include <stdint.h>

#include "tty.h"
#include "debug.h"
#include "display.h"
#include "memory.h"
#include "panic.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

static int is_printable_char(char chr);

static uint64_t tty_get_position_fb_offset(uint32_t x, uint32_t y);

static tty_mode_t tty_mode;

static uint8_t font_buf[TTY_MAX_FONT_DATA_SIZE];
static font_t* font = (void*)font_buf;

static uint8_t frame_contents[TTY_MAX_COLS * TTY_MAX_ROWS];

static uint8_t tty_cursor_lit;
static uint32_t tty_cursor_x, tty_cursor_y;

void tty_initialise(boot_info_t* boot_info) {
    panicif(boot_info->font == NULL || boot_info->font_size == 0, "TTY: Font not found.");

    // VMM isn't initialised; in order to guarantee a valid virtual
    // address for `font`, it needs to be memcpy-ed into kernel pages
    memcpy(font, boot_info->font, boot_info->font_size);
    panicif(font->glyph_height == 0 || font->glyph_width == 0, "TTY: Invalid font.");

    tty_mode = (tty_mode_t){
        .tty_cols = (boot_info->gop_mode->Info->HorizontalResolution - 2*TTY_PADDING) / font->glyph_width,
        .tty_rows = (boot_info->gop_mode->Info->VerticalResolution - 2*TTY_PADDING) / font->glyph_height,
    };

    kernel_log("TTY: Initialised with dimensions %dx%d characters (Font size %dx%d px)",
            tty_mode.tty_cols, tty_mode.tty_rows, font->glyph_width, font->glyph_height);
}

static int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

size_t tty_rows() {
    return tty_mode.tty_rows;
}

size_t tty_cols() {
    return tty_mode.tty_cols;
}

void tty_clear() {
    fb_memset_non_temporal(framebuffer, 0, video_mode.stride*video_mode.yres*sizeof(uint32_t));
    memset(frame_contents, 0, tty_mode.tty_cols*tty_mode.tty_rows);
}

void tty_scroll() {
    uint8_t* new_frame_contents = frame_contents + tty_mode.tty_cols;

    // memmove() can't be used here; reading from framebuffer is extremely slow.
    for (size_t i = 0; i < tty_mode.tty_rows; i++) {
        for (size_t j = 0; j < tty_mode.tty_cols; j++) {
            if (new_frame_contents[tty_mode.tty_cols * i + j] == '\0') new_frame_contents[tty_mode.tty_cols * i + j] = ' ';
            tty_putc_at_pos(new_frame_contents[tty_mode.tty_cols * i + j], j, i);
        }
    }
}

static uint64_t tty_get_position_fb_offset(uint32_t x, uint32_t y) {
    uint32_t px = TTY_PADDING + x * font->glyph_width;
    uint32_t py = TTY_PADDING + y * font->glyph_height;

    return video_mode.stride*py + px;
}

void tty_putc_at_pos(char chr, uint32_t x, uint32_t y) {
    if (!is_printable_char(chr)) return;

    if (frame_contents[y * tty_mode.tty_cols + x] == chr) return;

    uint32_t fb_offset = tty_get_position_fb_offset(x, y);
    uint32_t font_offset = (chr-32) * font->glyph_width;
    uint32_t font_image_width = NUM_PRINT_CHARS * font->glyph_width;

    for (uint32_t i = 0; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            framebuffer[fb_offset + video_mode.stride * i + j] = font->font_data[font_image_width * i + font_offset + j];
        }
    }

    frame_contents[y * tty_mode.tty_cols + x] = chr;
}

void tty_set_cursor_draw_pos(uint32_t x, uint32_t y) {
    tty_cursor_x = x;
    tty_cursor_y = y;
}

void tty_toggle_cursor() {
    uint64_t fb_offset = tty_get_position_fb_offset(tty_cursor_x, tty_cursor_y);

    for (uint32_t i = font->glyph_height - TTY_CURSOR_HEIGHT; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            framebuffer[video_mode.stride * i + fb_offset + j] = ~framebuffer[video_mode.stride * i + fb_offset + j];
        }
    }

    tty_cursor_lit ^= 1;
}

void tty_enable_cursor() {
    if (!tty_cursor_lit) tty_toggle_cursor();
}

void tty_disable_cursor() {
    if (tty_cursor_lit) tty_toggle_cursor();
}
