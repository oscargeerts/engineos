#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "bga.h"
#include "time.h"
#include "print.h"
#include "keyboard.h"

#include "shell.h"

extern font_t font;

volatile uint8_t cmd_ready = 0;
static uint64_t cmd_buf_idx = 0;
static uint64_t cursor_idx = 0;
static char vterm_buf[MAX_VTERM_ROWS * KP_COLS];

// Called by Keyboard ISR
void sh_key_update(uint8_t key, uint8_t key_released) {
    if (key_released) return;
    if (key & IS_CONTROL_KEY) return sh_control_update(key);
    if (key == KEY_ENTER) {cmd_ready = 1; return;}

    char key_char = key_get_char(key);
    
    kp_putc(key_char);

    vterm_buf[cursor_idx] = key_char;
    if (key_char == '\b') vterm_buf[cursor_idx -= 2] = '\0';

    cursor_idx++;
    cmd_buf_idx++;
}

void sh_control_update(uint8_t key) {
    switch (key) {
        case CKEY_LEFT: cursor_idx--; cmd_buf_idx--; break;
        case CKEY_RIGHT: if (vterm_buf[cursor_idx] != '\0') cursor_idx++; break;
    }
}

void sh_draw_cursor() {
    uint64_t fb_offset = kp_get_position_fb_offset(cursor_idx % KP_COLS, cursor_idx / KP_COLS);

    for (int i = font.glyph_height - CURSOR_HEIGHT; i < font.glyph_height; i++) {
        for (int j = 0; j < font.glyph_width; j++) {
            framebuffer[XRES * i + fb_offset + j] = ~framebuffer[XRES * i + fb_offset + j];
        }
    }
}

void sh_recieve_input() {
    while (!cmd_ready) {
        sh_draw_cursor();
        sleep_ms(500);
    }
}

void sh_process_command() {
    kp_printf("\nUnknown command.  Try again.");
    
    cmd_ready = 0;
}

void sh_main() {
    kp_clear();
    kp_set_pos(0, 0);

    kp_printf("Welcome.\n");

    for (;;) {
        kp_printf("\n> ");
        cursor_idx = kp_get_curr_idx();

        sh_recieve_input();
        sh_process_command();
    }
}
