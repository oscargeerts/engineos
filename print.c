#include <stddef.h>
#include <stdint.h>
#include "print.h"
#include "memory.h"

static const uint16_t* vram = (uint16_t*)0xb8000;
static uint16_t* curr_pos = (uint16_t*)0xb8000;
static uint8_t colour = 0x0f; // FG = Bright White, BG = Black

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
