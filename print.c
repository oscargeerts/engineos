#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include "print.h"
#include "memory.h"
#include "vesa.h"

static const uint16_t* vram = (uint16_t*)0xb8000;
static uint16_t* curr_pos = (uint16_t*)0xb8000;
static uint8_t colour = 0x0f; // FG = Bright White, BG = Black

static uint32_t kp_curr_x_pos = 0;
static uint32_t kp_curr_y_pos = 0;

extern font_t font;

uint16_t get_position() {
    uint8_t x = (curr_pos - vram) % COLS;
    uint8_t y = (curr_pos - vram) / COLS;

    return ((uint16_t)x << 8) | y;
}

int set_position(uint8_t x, uint8_t y) {
    if (x < 0 || x > COLS) return 1;
    if (y < 0 || y > ROWS) return 1;

    curr_pos = (uint16_t*)&(vram[y*COLS + x]);
    return 0;
}

void set_colour(uint8_t new_colour) {
    colour = new_colour;
}

void tclear() {
    memset((void*)vram, 0, 2*ROWS*COLS);
}

void tscroll() {
    memmove((void*)vram, (void*)vram + 2*COLS, 2*(ROWS-1)*COLS);
    memset((void*)vram + 2*(ROWS-1)*COLS, 0, 2*COLS);
}

void tnewline() {
    uint8_t x = get_position() >> 8;
    uint8_t y = get_position() & 0xff;

    if (y == ROWS-1) {
        tscroll();
        set_position(0, y);
        return;
    }

    set_position(0, y+1);
} 

int tputs(char* str) {
    if (str == NULL) return 0;

    int i = 0;
    for (; str[i]; i++) {
        if (str[i] == '\n') {
            tnewline();
            continue;
        }
        *curr_pos = colour << 8 | str[i];
        curr_pos++;
        if (get_position() == ((COLS-1)<<8|(ROWS-1))) {
            tscroll();
            set_position(0, ROWS-1);
        }
    }

    return i;
}

void tprint_hex(uint64_t n) {
    static char* chr = "0123456789abcdef";

    char buf[19];
    memset((void*)buf, 0, 18);
    buf[0] = '0';
    buf[1] = 'x';
    buf[18] = 0;

    for (int i = 0; i < 16; i++) {
        buf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }
  
    tputs(buf);
}

void print_font_data() {
    tprint_hex((uint64_t)(&font.font_data));
    tnewline();
    tprint_hex(font.glyph_width);
    tnewline();
    tprint_hex(font.glyph_height);
    tnewline();
}

void draw_font_image(uint32_t* framebuffer) {
    for (int i = 0; i < font.glyph_height; i++) {
        for (int j = 0; j < PRINTABLE_CHARS*font.glyph_width; j++) {
            framebuffer[3440*i + j] = font.font_data[1995*i + j];
        }
    }
}

int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

uint64_t kp_get_position_fb_offset(uint32_t x, uint32_t y) {
    uint32_t px = KP_PADDING + x * font.glyph_width;
    uint32_t py = KP_PADDING + y * font.glyph_height;

    return XRES*py + px;
}

void kp_clear(uint32_t* framebuffer) {
    memset((void*)framebuffer, 0, XRES*YRES*sizeof(uint32_t));
}

void kp_scroll(uint32_t* framebuffer) {
    memmove((void*)(framebuffer + kp_get_position_fb_offset(0, 0)),
            (void*)(framebuffer + kp_get_position_fb_offset(0, 1)),
            kp_get_position_fb_offset(0, KP_ROWS - 1) * sizeof(uint32_t));
    memset((void*)(framebuffer + kp_get_position_fb_offset(0, KP_ROWS-1)),
            0,
            kp_get_position_fb_offset(0, 1) * sizeof(uint32_t));
}

void kp_newline(uint32_t* framebuffer) {
    kp_curr_x_pos = 0;
    kp_curr_y_pos++;

    if (kp_curr_y_pos == KP_ROWS) {
        kp_scroll(framebuffer);
        kp_curr_y_pos--;
        return;
    }
}

void kp_putc_at_pos(uint32_t* framebuffer, char chr, uint32_t x, uint32_t y) {
    if (!is_printable_char(chr)) return;

    uint32_t fb_offset = kp_get_position_fb_offset(x, y);
    uint32_t font_offset = (chr-32) * font.glyph_width;

    for (int i = 0; i < font.glyph_height; i++) {
        for (int j = 0; j < font.glyph_width; j++) {
            uint32_t font_image_width = PRINTABLE_CHARS * font.glyph_width;
            framebuffer[XRES * i + fb_offset + j] = font.font_data[font_image_width * i + font_offset + j];
        }
    }
}

int kp_puts(uint32_t* framebuffer, char* str) {
    if (str == NULL) return 0;

    int i = 0;
    for (; str[i]; i++) {
        if (str[i] == '\n') {
            kp_newline(framebuffer);
            continue;
        }

        kp_putc_at_pos(framebuffer, str[i], kp_curr_x_pos, kp_curr_y_pos);
        
        kp_curr_x_pos++;

        if (kp_curr_x_pos == KP_COLS) {
            kp_newline(framebuffer);
        }
    }

    return i;
}

void kp_print_hex(uint32_t* framebuffer, uint64_t n) {
    static char* chr = "0123456789abcdef";

    char buf[19];
    memset((void*)buf, 0, 18);
    buf[0] = '0';
    buf[1] = 'x';
    buf[18] = 0;

    for (int i = 0; i < 16; i++) {
        buf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }
  
    kp_puts(framebuffer, buf);
}

int kp_printf(uint32_t* framebuffer, char* fmt, ...) {
    if (fmt == NULL) return 0;

    va_list args;
    va_start(args, fmt);

    int i = 0;
    for (; fmt[i]; i++) {
        if (fmt[i] == '%' && fmt[i+1] == 'x') {
            kp_print_hex(framebuffer, va_arg(args, uint64_t));
            i++;
            continue;
        }
        if (fmt[i] == '\n') {
            kp_newline(framebuffer);
            continue;
        }

        kp_putc_at_pos(framebuffer, fmt[i], kp_curr_x_pos, kp_curr_y_pos);
        
        kp_curr_x_pos++;

        if (kp_curr_x_pos == KP_COLS) {
            kp_newline(framebuffer);
        }
    }

    return i;
}
