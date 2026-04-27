#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "print.h"
#include "debug.h"
#include "memory.h"

#include "../arch/x86/io.h"
#include "../arch/x86/time.h"

#include "../drivers/bga.h"

#include "../fs/ext4.h"

static void kp_newline();
static void kp_tab();
static void kp_carriage_return();
static void kp_backspace();

static int sprint_hex(char* buf, uint64_t n);
static int sprint_decimal(char* buf, int64_t n);

static uint8_t frame_contents[KP_COLS * KP_ROWS];

static uint32_t kp_curr_x_pos = 0;
static uint32_t kp_curr_y_pos = 0;

static uint8_t __attribute__((aligned(0x1000))) font_buf[KP_FONT_DATA_SIZE];
font_t* font = (void*)font_buf;

int kp_load_font(const char* font_path) {
    kernel_log("PRINT: Loading font from %s to %x.", font_path, font_buf);

    errorif(ext4_read_file(font_buf, font_path) == -1, "PRINT: Font could not be loaded.");

    return 0;
}

void draw_font_image() {
    uint32_t font_image_width = PRINTABLE_CHARS * font->glyph_width;

    for (uint32_t i = 0; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font_image_width; j++) {
            framebuffer[XRES * i + j] = font->font_data[font_image_width * i + j];
        }
    }
}

int is_printable_char(char chr) {
    return (chr >= 32 && chr <= 126);
}

uint64_t kp_get_position_fb_offset(uint32_t x, uint32_t y) {
    uint32_t px = KP_PADDING + x * font->glyph_width;
    uint32_t py = KP_PADDING + y * font->glyph_height;

    return XRES*py + px;
}

void kp_clear() {
    memset((void*)framebuffer, 0, XRES*YRES*sizeof(uint32_t));
    memset(frame_contents, 0, KP_COLS*KP_ROWS);
}

void kp_set_pos(uint32_t x, uint32_t y) {
    kp_curr_x_pos = x;
    kp_curr_y_pos = y;
}

void kp_scroll() {
    memmove((void*)(framebuffer + kp_get_position_fb_offset(0, 0)),
            (void*)(framebuffer + kp_get_position_fb_offset(0, 1)),
            kp_get_position_fb_offset(0, KP_ROWS - 1) * sizeof(uint32_t));
    memset((void*)(framebuffer + kp_get_position_fb_offset(0, KP_ROWS-1)),
            0,
            kp_get_position_fb_offset(0, 1) * sizeof(uint32_t));

    memmove(frame_contents, frame_contents + KP_COLS, (KP_ROWS - 1) * KP_COLS);
    memset(frame_contents + (KP_ROWS - 1) * KP_COLS, 0, KP_COLS);

    kp_curr_y_pos--;
}

uint64_t kp_get_curr_idx() {
    return kp_curr_y_pos*KP_COLS + kp_curr_x_pos;
}

static void kp_newline() {
    kp_curr_x_pos = 0;
    kp_curr_y_pos++;

    if (kp_curr_y_pos == KP_ROWS) kp_scroll();
}

static void kp_tab() {
    if (kp_curr_x_pos >= KP_COLS - 1) return;
    kp_curr_x_pos += 4-(kp_curr_x_pos % 4);
}

static void kp_carriage_return() {
    kp_curr_x_pos = 0;
}

static void kp_backspace() {
    if (kp_curr_x_pos == 0) return;

    kp_curr_x_pos--;
    kp_putc_at_pos(' ', kp_curr_x_pos, kp_curr_y_pos);
}

void kp_putc_at_pos(char chr, uint32_t x, uint32_t y) {
    if (!is_printable_char(chr)) return;
    if (frame_contents[y * KP_COLS + x] == chr) return;

    uint32_t fb_offset = kp_get_position_fb_offset(x, y);
    uint32_t font_offset = (chr-32) * font->glyph_width;
    uint32_t font_image_width = PRINTABLE_CHARS * font->glyph_width;

    for (uint32_t i = 0; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            framebuffer[fb_offset + XRES * i + j] = font->font_data[font_image_width * i + font_offset + j];
        }
    }

    frame_contents[y * KP_COLS + x] = chr;
}

void kp_putc(char chr) {
    switch (chr) {
    case '\n': {kp_newline(); return;}
    case '\t': {kp_tab(); return;}
    case '\r': {kp_carriage_return(); return;}
    case '\b': {kp_backspace(); return;}
    default:
        if (!is_printable_char(chr)) return;

        kp_putc_at_pos(chr, kp_curr_x_pos++, kp_curr_y_pos);

        if (kp_curr_x_pos == KP_COLS) kp_newline();
    }
}

int kp_puts(char* str) {
    if (str == NULL) return 0;

    int i = 0;
    for (; str[i]; i++) kp_putc(str[i]);

    return i;
}

int kp_printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    char buf[MAX_PRINTF_LEN];
    memset(buf, 0, MAX_PRINTF_LEN);

    int len = vsprintf(buf, fmt, args);
    kp_puts(buf);

    return len;
}

int sputc(char* buf, char chr) {
    *buf = chr;
    return 1;
}

int sputs(char* buf, const char* str) {
    strcpy(buf, str);
    return strlen(str);
}

static int sprint_hex(char* buf, uint64_t n) {
    static const char* chr = "0123456789abcdef";

    char strbuf[U64_MAX_HEX_DIGITS + 1];
    memset((void*)strbuf, 0, U64_MAX_HEX_DIGITS + 1);
    strbuf[0] = '0';
    strbuf[1] = 'x';

    for (int i = 0; i < U64_MAX_HEX_DIGITS - 2; i++) {
        strbuf[i+2] = chr[n >> (4*(15-i)) & 0xf];
    }
  
    sputs(buf, strbuf);
    return strlen(strbuf);
}

static int sprint_decimal(char* buf, int64_t n) {
    char strbuf[U64_MAX_DECIMAL_DIGITS + 1];
    memset(strbuf, 0, U64_MAX_DECIMAL_DIGITS + 1);
    
    uint8_t is_negative = (n < 0);
    int64_t magnitude = is_negative ? -n : n;

    uint8_t idx = U64_MAX_DECIMAL_DIGITS - 1;
    do {
        strbuf[idx] = '0' + magnitude % 10;
        magnitude /= 10;
        idx--;
    } while (magnitude);
    
    if (is_negative) {
        strbuf[idx] = '-';
        idx--;
    }

    sputs(buf, strbuf + idx + 1);
    return strlen(strbuf + idx + 1);
}

int sprintf(char* buf, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    return vsprintf(buf, fmt, args);
}

int vsprintf(char* buf, const char* fmt, va_list args) {
    if (fmt == NULL) return 0;

    int len = 0;
    for (int i = 0; fmt[i]; i++) {
        if (fmt[i] != '%') {
            len += sputc(buf + len, fmt[i]);
            continue;
        }

        switch (fmt[i + 1]) {
            case 'd': len += sprint_decimal(buf + len, va_arg(args, int64_t)); break;
            case 'x': len += sprint_hex(buf + len, va_arg(args, uint64_t)); break;
            case 's': len += sputs(buf + len, va_arg(args, const char*)); break;
        }
        i++;
    }

    va_end(args);

    return len;
}
