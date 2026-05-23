#include <stdint.h>

#include "tty.h"
#include "debug.h"
#include "memory.h"

#include "../arch/x86/io.h"

#include "../drivers/bga.h"

#include "../fs/ext4.h"

static int is_printable_char(char chr);

static uint64_t tty_get_position_fb_offset(uint32_t x, uint32_t y);

static tty_video_mode_t video_mode;

static uint8_t font_buf[TTY_FONT_DATA_SIZE];
static font_t* font = (void*)font_buf;

static uint8_t frame_contents[TTY_COLS * (TTY_ROWS + 1)];

static uint8_t tty_cursor_lit;
static uint32_t tty_cursor_x, tty_cursor_y;

void tty_initialise(EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* gop_mode, void* boot_font_buf) {
    // VMM isn't initialised; in order to guarantee a valid virtual
    // address for `font`, it needs to be memcpy-ed into kernel pages
    memcpy(font, boot_font_buf, sizeof(font_buf));

    void *fb_vaddr = VMM_map_framebuffer(gop_mode->FrameBufferBase);

    video_mode = (tty_video_mode_t){
        .framebuffer = fb_vaddr,
        .xres = gop_mode->Info->HorizontalResolution,
        .yres = gop_mode->Info->VerticalResolution,
        .stride = gop_mode->Info->PixelsPerScanLine,
    };

    kernel_log("TTY: Set video mode to %dx%d (Framebuffer: %x, Stride: %d, Pixel format: %d)", 
            video_mode.xres, video_mode.yres, video_mode.framebuffer, video_mode.stride, gop_mode->Info->PixelFormat);
}

static int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

uint32_t tty_rows() {
    return TTY_ROWS;
}

uint32_t tty_cols() {
    return TTY_COLS;
}

void tty_clear() {
    memset_framebuffer_non_temporal(video_mode.framebuffer, 0, video_mode.xres*video_mode.yres*sizeof(uint32_t));
    memset(frame_contents, 0, TTY_COLS*TTY_ROWS);
}

void tty_scroll() {
    uint8_t* new_frame_contents = frame_contents + TTY_COLS;

    // memmove() can't be used here; reading from framebuffer is extremely slow.
    for (int i = 0; i < TTY_ROWS; i++) {
        for (int j = 0; j < TTY_COLS; j++) {
            if (new_frame_contents[TTY_COLS * i + j] == '\0') new_frame_contents[TTY_COLS * i + j] = ' ';
            tty_putc_at_pos(new_frame_contents[TTY_COLS * i + j], j, i);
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

    if (frame_contents[y * TTY_COLS + x] == chr) return;

    uint32_t fb_offset = tty_get_position_fb_offset(x, y);
    uint32_t font_offset = (chr-32) * font->glyph_width;
    uint32_t font_image_width = PRINTABLE_CHARS * font->glyph_width;

    for (uint32_t i = 0; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            video_mode.framebuffer[fb_offset + video_mode.stride * i + j] = font->font_data[font_image_width * i + font_offset + j];
        }
    }

    frame_contents[y * TTY_COLS + x] = chr;
}

void tty_set_cursor_draw_pos(uint32_t x, uint32_t y) {
    tty_cursor_x = x;
    tty_cursor_y = y;
}

void tty_toggle_cursor() {
    uint64_t fb_offset = tty_get_position_fb_offset(tty_cursor_x, tty_cursor_y);

    for (uint32_t i = font->glyph_height - TTY_CURSOR_HEIGHT; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            video_mode.framebuffer[video_mode.stride * i + fb_offset + j] = ~video_mode.framebuffer[video_mode.stride * i + fb_offset + j];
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

void __attribute__((naked)) memset_framebuffer_non_temporal(void*, uint8_t, size_t){
    __asm__ volatile(
        "mov eax, esi;"
        "vmovd xmm0, eax;"
        "vpbroadcastb ymm0, xmm0;"

        "1:;"
        "vmovntdq [rdi], ymm0;"
        "add rdi, 32;"
        "sub rdx, 32;"
        "jnz 1b;"

        "ret"
    );
}
