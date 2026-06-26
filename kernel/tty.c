#include <stdint.h>

#include "tty.h"
#include "debug.h"
#include "memory.h"
#include "panic.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/vmm.h"

static int is_printable_char(char chr);

static uint64_t tty_get_position_fb_offset(uint32_t x, uint32_t y);

static tty_video_mode_t video_mode;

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

    panicif(boot_info->gop_mode == NULL, "TTY: Video mode information not found.");
    panicif(boot_info->gop_mode->FrameBufferBase == 0, "TTY: Framebuffer not found.");
    panicif(boot_info->gop_mode->FrameBufferSize == 0 ||
            boot_info->gop_mode->Info == NULL ||
            boot_info->gop_mode->SizeOfInfo == 0 ||
            boot_info->gop_mode->Info->HorizontalResolution == 0 ||
            boot_info->gop_mode->Info->VerticalResolution == 0,
            "TTY: Invalid video mode.");

    void *fb_vaddr = VMM_map_framebuffer(boot_info->gop_mode->FrameBufferBase);

    video_mode = (tty_video_mode_t){
        .framebuffer = fb_vaddr,
        .xres = boot_info->gop_mode->Info->HorizontalResolution,
        .yres = boot_info->gop_mode->Info->VerticalResolution,
        .stride = boot_info->gop_mode->Info->PixelsPerScanLine,

        .tty_cols = (boot_info->gop_mode->Info->HorizontalResolution - 2*TTY_PADDING) / font->glyph_width,
        .tty_rows = (boot_info->gop_mode->Info->VerticalResolution - 2*TTY_PADDING) / font->glyph_height,
    };

    kernel_log("TTY: Set video mode to %dx%d (Framebuffer: %x, Stride: %d, Pixel format: %d)", 
            video_mode.xres, video_mode.yres, video_mode.framebuffer, video_mode.stride, boot_info->gop_mode->Info->PixelFormat);
    kernel_log("TTY: Initialised with dimensions %dx%d characters (Font size %dx%d px)",
            video_mode.tty_cols, video_mode.tty_rows, font->glyph_width, font->glyph_height);
}

static int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

size_t tty_rows() {
    return video_mode.tty_rows;
}

size_t tty_cols() {
    return video_mode.tty_cols;
}

void tty_clear() {
    memset_framebuffer_non_temporal(video_mode.framebuffer, 0, video_mode.xres*video_mode.yres*sizeof(uint32_t));
    memset(frame_contents, 0, video_mode.tty_cols*video_mode.tty_rows);
}

void tty_scroll() {
    uint8_t* new_frame_contents = frame_contents + video_mode.tty_cols;

    // memmove() can't be used here; reading from framebuffer is extremely slow.
    for (size_t i = 0; i < video_mode.tty_rows; i++) {
        for (size_t j = 0; j < video_mode.tty_cols; j++) {
            if (new_frame_contents[video_mode.tty_cols * i + j] == '\0') new_frame_contents[video_mode.tty_cols * i + j] = ' ';
            tty_putc_at_pos(new_frame_contents[video_mode.tty_cols * i + j], j, i);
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

    if (frame_contents[y * video_mode.tty_cols + x] == chr) return;

    uint32_t fb_offset = tty_get_position_fb_offset(x, y);
    uint32_t font_offset = (chr-32) * font->glyph_width;
    uint32_t font_image_width = NUM_PRINT_CHARS * font->glyph_width;

    for (uint32_t i = 0; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            video_mode.framebuffer[fb_offset + video_mode.stride * i + j] = font->font_data[font_image_width * i + font_offset + j];
        }
    }

    frame_contents[y * video_mode.tty_cols + x] = chr;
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
