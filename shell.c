#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "memory.h"
#include "bga.h"
#include "time.h"
#include "print.h"
#include "keyboard.h"
#include "shell.h"

extern font_t font;

static char vterm_buf[MAX_VTERM_ROWS * KP_COLS];

volatile uint8_t cmd_ready = 0;
static uint64_t cmd_buf_idx = 0;

static uint64_t cursor_idx = 0;
static int cursor_draw_offset = 0;

static uint8_t cursor_on = 0;

// Called by Keyboard ISR
void sh_key_update(uint8_t key, uint8_t key_released) {
    if (key_released) return;
    if (cursor_on) sh_draw_cursor();
    if (key & IS_CONTROL_KEY) return sh_control_update(key);
    if (key == KEY_BACKSPACE) return sh_backspace();
    if (key == KEY_ENTER && !cmd_ready) {cmd_ready = 1; return;}

    if (vterm_buf[cursor_idx] != '\0') strmove(vterm_buf + cursor_idx + 1, vterm_buf + cursor_idx);
    vterm_buf[cursor_idx] = key_get_char(key);

    cursor_idx++;
    sh_draw_frame();
    sh_draw_cursor();
}

void sh_control_update(uint8_t key) {
    switch (key) {
        case CKEY_LEFT: 
            if (cursor_idx > cmd_buf_idx) {cursor_idx--; cursor_draw_offset--;}
            break;
        case CKEY_RIGHT: 
            if (vterm_buf[cursor_idx] != '\0') {cursor_idx++; cursor_draw_offset++;}
            break;
    }
    
    sh_draw_cursor();
}

void sh_backspace() {
    if (cursor_idx == cmd_buf_idx) return;

    int len = strlen(vterm_buf);
    char last_char = vterm_buf[len - 1];
    vterm_buf[len - 1] = ' ';
    sh_draw_frame();
    
    if (vterm_buf[cursor_idx] != '\0') {
        strmove(vterm_buf + cursor_idx - 1, vterm_buf + cursor_idx);
        vterm_buf[len - 2] = last_char;
        sh_draw_frame();
    }

    vterm_buf[len - 1] = '\0';
    cursor_idx--;
}

void sh_printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    cursor_idx += sprintf(vterm_buf + cursor_idx, fmt, args);
}

void sh_get_cursor_draw_pos(uint64_t* x, uint64_t* y) {
    *x = 0;
    *y = 0;

    for (int i = 0; vterm_buf[i]; i++) {
        switch (vterm_buf[i]) {
            case '\n': *x = 0; (*y)++; break;
            case '\t': *x = *x + 4 - (*x % 4); break;
            default: (*x)++;
        }

        if (*x == KP_COLS) {
            *x = 0;
            (*y)++;
        }
    }
    
    *x += cursor_draw_offset;
}

void sh_draw_cursor() {
    uint64_t cursor_draw_x = 0, cursor_draw_y = 0;
    sh_get_cursor_draw_pos(&cursor_draw_x, &cursor_draw_y);

    uint64_t fb_offset = kp_get_position_fb_offset(cursor_draw_x, cursor_draw_y);

    for (int i = font.glyph_height - CURSOR_HEIGHT; i < font.glyph_height; i++) {
        for (int j = 0; j < font.glyph_width; j++) {
            framebuffer[XRES * i + fb_offset + j] = ~framebuffer[XRES * i + fb_offset + j];
        }
    }

    cursor_on ^= 1;
}

void sh_draw_frame() {
    kp_puts(vterm_buf);
    kp_set_pos(0, 0);
}

void sh_recieve_input() {
    static uint64_t last_blink_ms = 0;
    
    cmd_ready = 0;
    while (!cmd_ready) {
        if (system_clock_ms < last_blink_ms + CURSOR_BLINK_DURATION_MS) continue;
        sh_draw_cursor();
        last_blink_ms = system_clock_ms;
    }
}

void sh_process_command() {
    char cmd_buf[MAX_CMD_LEN];

    if (vterm_buf[cmd_buf_idx] == '\0') return;

    memcpy(cmd_buf, vterm_buf + cmd_buf_idx, MAX_CMD_LEN);

    sh_printf("\nUnknown command: ");
    sh_printf(cmd_buf);
    sh_printf(".  Try again.");
    
    sh_draw_frame();
    cursor_draw_offset = 0;
}

void sh_main() {
    kp_clear();

    sh_printf("Welcome.\n");

    for (;;) {
        sh_printf("\n> ");
        cmd_buf_idx = cursor_idx;

        sh_draw_frame();
        sh_recieve_input();
        sh_process_command();
    }
}
