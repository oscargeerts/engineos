#include <stddef.h>
#include <stdint.h>
#include "print.h"

static const uint16_t* vram = (uint16_t*)0xb8000;
static uint16_t* curr_pos = (uint16_t*)0xb8000;
static uint8_t colour = 0x0f; // FG = Bright White, BG = Black

uint16_t get_position() {
    uint8_t x = (curr_pos - vram) % COLS;
    uint8_t y = (curr_pos - vram - x) / ROWS;

    return x << 8 | y;
}

int set_position(uint8_t x, uint8_t y) {
    if (x < 0 || x > COLS) return 1;
    if (y < 0 || y > ROWS) return 1;

    curr_pos = (uint16_t*)vram + y*COLS + x;
    return 0;
}

int set_colour(uint8_t new_colour) {
    colour = new_colour;
    return 0;
}

int tputs(char* str) {
    if (str == NULL) return 0;

    int i = 0;
    for (; str[i]; i++) {
        if (str[i] == '\n') {
            curr_pos -= get_position() >> 8;
            curr_pos += COLS;
            continue;
        }
        *curr_pos = colour << 8 | str[i];
        curr_pos++;
    }

    return i;
}
