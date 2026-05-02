#include <stdint.h>

#include "tty.h"
#include "debug.h"
#include "memory.h"

#include "../arch/x86/io.h"

#include "../drivers/bga.h"

#include "../fs/ext4.h"

static int is_printable_char(char chr);

static uint64_t tty_get_position_fb_offset(uint32_t x, uint32_t y);

static void vga_clear();
static void vga_scroll();
static void vga_putc_at_pos(char chr, int x, int y);
static void vga_update_cursor(int x, int y);

uint32_t* tty_framebuffer = NULL;

static uint8_t __attribute__((aligned(0x1000))) font_buf[TTY_FONT_DATA_SIZE];
font_t* font = (void*)font_buf;

static uint8_t frame_contents[TTY_COLS * TTY_ROWS];

static uint8_t tty_cursor_lit;
static uint32_t tty_cursor_x, tty_cursor_y;

void tty_set_framebuffer(uint32_t* fb) {
    tty_framebuffer = fb;
}

int tty_load_font(const char* font_path) {
    kernel_log("TTY: Loading font from %s to %x.", font_path, font_buf);

    errorif(ext4_read_file(font_buf, font_path) == -1, "TTY: Font could not be loaded.");

    return 0;
}

static int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

uint32_t tty_rows() {
    if (!TTY_IS_GRAPHICAL()) return VGA_ROWS;
    return TTY_ROWS;
}

uint32_t tty_cols() {
    if (!TTY_IS_GRAPHICAL()) return VGA_COLS;
    return TTY_COLS;
}

void tty_clear() {
    if (!TTY_IS_GRAPHICAL()) {vga_clear(); return;}

    memset((void*)framebuffer, 0, XRES*YRES*sizeof(uint32_t));
    memset(frame_contents, 0, TTY_COLS*TTY_ROWS);
}

void tty_scroll() {
    if (!TTY_IS_GRAPHICAL()) {vga_scroll(); return;}

    memmove((void*)(framebuffer + tty_get_position_fb_offset(0, 0)),
            (void*)(framebuffer + tty_get_position_fb_offset(0, 1)),
            tty_get_position_fb_offset(0, TTY_ROWS - 1) * sizeof(uint32_t));
    memset((void*)(framebuffer + tty_get_position_fb_offset(0, TTY_ROWS-1)),
            0,
            tty_get_position_fb_offset(0, 1) * sizeof(uint32_t));

    memmove(frame_contents, frame_contents + TTY_COLS, (TTY_ROWS - 1) * TTY_COLS);
    memset(frame_contents + (TTY_ROWS - 1) * TTY_COLS, 0, TTY_COLS);
}

static uint64_t tty_get_position_fb_offset(uint32_t x, uint32_t y) {
    uint32_t px = TTY_PADDING + x * font->glyph_width;
    uint32_t py = TTY_PADDING + y * font->glyph_height;

    return XRES*py + px;
}

void tty_putc_at_pos(char chr, uint32_t x, uint32_t y) {
    if (!is_printable_char(chr)) return;
    
    if (!TTY_IS_GRAPHICAL()) {vga_putc_at_pos(chr, x, y); return;}

    if (frame_contents[y * TTY_COLS + x] == chr) return;

    uint32_t fb_offset = tty_get_position_fb_offset(x, y);
    uint32_t font_offset = (chr-32) * font->glyph_width;
    uint32_t font_image_width = PRINTABLE_CHARS * font->glyph_width;

    for (uint32_t i = 0; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            framebuffer[fb_offset + XRES * i + j] = font->font_data[font_image_width * i + font_offset + j];
        }
    }

    frame_contents[y * TTY_COLS + x] = chr;
}

void tty_set_cursor_draw_pos(uint32_t x, uint32_t y) {
    tty_cursor_x = x;
    tty_cursor_y = y;
}

void tty_toggle_cursor() {
    if (TTY_IS_GRAPHICAL()) vga_update_cursor(tty_cursor_x, tty_cursor_y);

    uint64_t fb_offset = tty_get_position_fb_offset(tty_cursor_x, tty_cursor_y);

    for (uint32_t i = font->glyph_height - TTY_CURSOR_HEIGHT; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            framebuffer[XRES * i + fb_offset + j] = ~framebuffer[XRES * i + fb_offset + j];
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

static void vga_clear() {
    // A "rep stos" including the cursor position irreversibly disables it;
    // move cursor to (0, 0) and don't include the first bytes in the clear.
    vga_update_cursor(0, 0);

    __asm__ volatile(
        "push rdi\n\t"

        // memset(VGA_VRAM + 4, 0, 2*(VGA_COLS*VGA_ROWS - 1));
        "xor eax, eax\n\t"
        "mov rdi, %0\n\t"
        "mov ecx, 0x1e3\n\t"
        "rep stosq\n\t"

        "pop rdi"
        :
        : "i"(VGA_VRAM + 4)
    );
}

static void vga_scroll() {
    __asm__ volatile(
        "push rdi\n\t"
        "push rsi\n\t"

        // memmove(VGA_VRAM, VGA_VRAM + VGA_COLS, 2*(VGA_ROWS-1)*VGA_COLS);
        "mov rdi, %0\n\t"
        "mov rsi, %1\n\t"
        "mov ecx, 0x1e0\n\t"
        "rep movsq\n\t"

        // memset(VGA_VRAM + (VGA_ROWS-1)*VGA_COLS, 0, 2*VGA_COLS);
        "xor eax, eax\n\t"
        "mov ecx, 0x14\n\t"
        "rep stosq\n\t"

        "pop rsi\n\t"
        "pop rdi"
        :
        : "i"(VGA_VRAM), "i"(VGA_VRAM + VGA_COLS)
    );
}

static void vga_putc_at_pos(char chr, int x, int y) {
    VGA_VRAM[VGA_COLS * y + x] = VGA_COLOUR << 8 | chr;
}

static void vga_update_cursor(int x, int y) {
	uint16_t pos = y * VGA_COLS + x;

	outb(VGA_INDEX_PORT, VGA_CURSOR_POS_LOW);
	outb(VGA_DATA_PORT, pos & 0xff);
	outb(VGA_INDEX_PORT, VGA_CURSOR_POS_HIGH);
	outb(VGA_DATA_PORT, pos >> 8);
}
