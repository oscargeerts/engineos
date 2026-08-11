#include <stdbool.h>
#include <stdint.h>

#include "tty.h"
#include "debug.h"
#include "device.h"
#include "display.h"
#include "macros.h"
#include "memory.h"
#include "panic.h"

static __attribute__((section("dev_tty_rodata"))) tty_mode_t mode;
static __attribute__((section("dev_tty_data"))) tty_cursor_t cursor;
static __attribute__((section("dev_tty_bss"))) char frame_contents[TTY_MAX_COLS * TTY_MAX_ROWS];
static __attribute__((section("dev_tty_bss"))) uint8_t font_buf[TTY_MAX_FONT_DATA_SIZE];

extern char __start_dev_tty_text, __stop_dev_tty_text;
extern char __start_dev_tty_data, __stop_dev_tty_data;
extern char __start_dev_tty_rodata, __stop_dev_tty_rodata;
extern char __start_dev_tty_bss, __stop_dev_tty_bss;

static dev_section_t sections[TTY_NUM_DEVICE_SECTIONS];

__attribute__((section("dev_tty_data"))) tty_t tty = {
    .font = (void*)font_buf,
    .mode = &mode,
    .display = &display,

    .frame_contents = frame_contents,
    .cursor = &cursor,

    .clear = tty_clear,
    .scroll = tty_scroll,

    .get_pos_fb_offset = tty_get_pos_fb_offset,
    .putc_at_pos = tty_putc_at_pos,
    .set_cursor_draw_pos = tty_set_cursor_draw_pos,

    .toggle_cursor = tty_toggle_cursor,
    .enable_cursor = tty_enable_cursor,
    .disable_cursor = tty_disable_cursor
};

void tty_initialise(boot_info_t* boot_info) {
    panicif(boot_info->font == NULL || boot_info->font_size == 0, "TTY: Font not found.");

    // VMM isn't initialised; in order to guarantee a valid virtual
    // address for `font`, it needs to be memcpy-ed into kernel pages
    memcpy(font_buf, boot_info->font, boot_info->font_size);
    panicif(tty.font->glyph_height == 0 || tty.font->glyph_width == 0, "TTY: Invalid font.");

    mode = (tty_mode_t){
        .cols = (boot_info->gop_mode->Info->HorizontalResolution - 2*TTY_PADDING) / tty.font->glyph_width,
        .rows = (boot_info->gop_mode->Info->VerticalResolution - 2*TTY_PADDING) / tty.font->glyph_height,
    };

    kernel_log("TTY: Initialised with dimensions %dx%d characters (Font size %dx%d px)",
            tty.mode->cols, tty.mode->rows, tty.font->glyph_width, tty.font->glyph_height);
}

tty_t* map_dev_tty(display_t* dp) {
    sections[0] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_tty_text),
        .num_pages = ((size_t)&__stop_dev_tty_text - (size_t)&__start_dev_tty_text) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.p = 1, .us = 1},
    };
    sections[1] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_tty_data),
        .num_pages = ((size_t)&__stop_dev_tty_data - (size_t)&__start_dev_tty_data) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.p = 1, .rw = 1, .us = 1},
    };
    sections[2] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_tty_rodata),
        .num_pages = ((size_t)&__stop_dev_tty_rodata - (size_t)&__start_dev_tty_rodata) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.p = 1, .us = 1},
    };
    sections[3] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_tty_rodata),
        .num_pages = ((size_t)&__stop_dev_tty_rodata - (size_t)&__start_dev_tty_rodata) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.p = 1, .rw = 1, .us = 1},
    };

    tty.display = dp;
    return (tty_t*)map_device(sections, TTY_NUM_DEVICE_SECTIONS, (void**)&tty, sizeof(tty));
}

void unmap_dev_tty(tty_t* t) {
    return unmap_device((void**)t, sizeof(tty_t), sections, TTY_NUM_DEVICE_SECTIONS);
}

void __attribute__((section("dev_tty_text"))) tty_clear(tty_t* this, uint32_t* fb) {
    this->display->fb_memset_non_temporal(fb, 0, this->display->video_mode->stride * this->display->video_mode->yres * sizeof(uint32_t));
    memset(this->frame_contents, 0, this->mode->cols*this->mode->rows);
}

void __attribute__((section("dev_tty_text"))) tty_scroll(tty_t* this, uint32_t* fb) {
    char* new_frame_contents = this->frame_contents + this->mode->cols;

    // memmove() can't be used here; reading from framebuffer is extremely slow.
    for (size_t i = 0; i < this->mode->rows; i++) {
        for (size_t j = 0; j < this->mode->cols; j++) {
            if (new_frame_contents[this->mode->cols * i + j] == '\0') new_frame_contents[this->mode->cols * i + j] = ' ';
            this->putc_at_pos(this, fb, new_frame_contents[this->mode->cols * i + j], j, i);
        }
    }
}

size_t __attribute__((section("dev_tty_text"))) tty_get_pos_fb_offset(tty_t* this, size_t x, size_t y) {
    size_t px = TTY_PADDING + x * this->font->glyph_width;
    size_t py = TTY_PADDING + y * this->font->glyph_height;

    return this->display->video_mode->stride*py + px;
}

void __attribute__((section("dev_tty_text"))) tty_putc_at_pos(tty_t* this, uint32_t* fb, char chr, size_t x, size_t y) {
    if (!is_printable_char(chr)) return;

    if (this->frame_contents[y * this->mode->cols + x] == chr) return;
    this->frame_contents[y * this->mode->cols + x] = chr;

    size_t fb_offset = this->get_pos_fb_offset(this, x, y);
    size_t font_offset = (chr-32) * this->font->glyph_width;
    size_t font_image_width = NUM_PRINT_CHARS * this->font->glyph_width;

    for (size_t i = 0; i < this->font->glyph_height; i++) {
        for (size_t j = 0; j < this->font->glyph_width; j++) {
            fb[fb_offset + this->display->video_mode->stride * i + j] = this->font->font_data[font_image_width * i + font_offset + j];
        }
    }
}

void __attribute__((section("dev_tty_text"))) tty_set_cursor_draw_pos(tty_t* this, size_t x, size_t y) {
    this->cursor->x = x;
    this->cursor->y = y;
}

void __attribute__((section("dev_tty_text"))) tty_toggle_cursor(tty_t* this, uint32_t* fb) {
    uint64_t fb_offset = this->get_pos_fb_offset(this, this->cursor->x, this->cursor->y);

    for (size_t i = this->font->glyph_height - TTY_CURSOR_HEIGHT; i < this->font->glyph_height; i++) {
        for (size_t j = 0; j < this->font->glyph_width; j++) {
            fb[this->display->video_mode->stride * i + fb_offset + j] = ~fb[this->display->video_mode->stride * i + fb_offset + j];
        }
    }

    this->cursor->lit ^= 1;
}

void __attribute__((section("dev_tty_text"))) tty_enable_cursor(tty_t* this, uint32_t* fb) {
    if (!this->cursor->lit) this->toggle_cursor(this, fb);
}

void __attribute__((section("dev_tty_text"))) tty_disable_cursor(tty_t* this, uint32_t* fb) {
    if (this->cursor->lit) this->toggle_cursor(this, fb);
}
