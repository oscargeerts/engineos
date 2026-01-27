#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "memory.h"
#include "bga.h"
#include "time.h"
#include "print.h"
#include "keyboard.h"
#include "shutils.h"

#include "shell.h"

extern font_t font;

static char vterm_buf[MAX_VTERM_ROWS * KP_COLS];

static int scroll_lines = 0;

volatile uint8_t shell_terminated = 0;

volatile uint8_t cmd_ready = 0;
static uint64_t cmd_buf_idx = 0;

static uint64_t cursor_idx = 0;

static uint8_t cursor_on = 0;

void sh_key_update(uint8_t key) {
    if (key == KEY_NONE) return;
    if (key & KEY_RELEASED) return;

    if (cursor_on) sh_draw_cursor();
    if (key & IS_CONTROL_KEY) return sh_handle_control_keys(key);
    if (key == KEY_BACKSPACE) return sh_backspace();
    if (key == KEY_ENTER && !cmd_ready) {cmd_ready = 1; return;}

    if (vterm_buf[cursor_idx] != '\0') strmove(vterm_buf + cursor_idx + 1, vterm_buf + cursor_idx);
    vterm_buf[cursor_idx] = key_get_char(key);

    cursor_idx++;
    sh_draw_frame();
    sh_draw_cursor();
}

void sh_handle_control_keys(uint8_t key) {
    switch (key) {
        case CKEY_DELETE:
            if (vterm_buf[cursor_idx] == '\0') return;
            strmove(vterm_buf + cursor_idx, vterm_buf + cursor_idx + 1);
            break;
        case CKEY_LEFT: 
            if (cursor_idx > cmd_buf_idx) cursor_idx--;
            break;
        case CKEY_RIGHT: 
            if (vterm_buf[cursor_idx] != '\0') cursor_idx++;
            break;
        case CKEY_PAGE_DOWN:
            //scroll_lines += 5;
            break;
        case CKEY_PAGE_UP:
            //scroll_lines -= 5;
            break;
    }
    
    sh_draw_frame();
    sh_draw_cursor();
}

void sh_backspace() {
    if (cursor_idx == cmd_buf_idx) return;

    strmove(vterm_buf + cursor_idx - 1, vterm_buf + cursor_idx);

    sh_draw_frame();
    cursor_idx--;
}

void sh_printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    
    cursor_idx += vsprintf(vterm_buf + cursor_idx, fmt, args);
    sh_draw_frame();
}

uint64_t sh_find_frame_idx() {
    int num_newlines = 0;
    uint64_t idx;
    for (idx = cursor_idx; idx > 0 && num_newlines < KP_ROWS - 1; idx--) {
        if (vterm_buf[idx] == '\n') num_newlines++;
    }

    return idx;
}

void sh_get_cursor_draw_pos(uint64_t* pos_x, uint64_t* pos_y) {
    uint64_t x = 0, y = 0;

    for (uint64_t idx = sh_find_frame_idx(); idx < cursor_idx && vterm_buf[idx]; idx++) {
        switch (vterm_buf[idx]) {
            case '\n': x = 0; y++; break;
            case '\t': x +=  4 - (x % 4); break;
            default: x++;
        }

        if (x == KP_COLS) {
            x = 0;
            y++;
        }
    }

    *pos_x = x;
    *pos_y = y;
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
    uint64_t idx = sh_find_frame_idx();

    for (int y = 0; y < KP_ROWS && vterm_buf[idx] != '\0'; y++, idx++) {
        int x;
        for (x = 0; x < KP_COLS && vterm_buf[idx] != '\0' && vterm_buf[idx] != '\n'; x++, idx++) {
            kp_putc_at_pos(vterm_buf[idx], x, y);
        }
        for (; x < KP_COLS; x++) {
            kp_putc_at_pos(' ', x, y);
        }
    }
}

void sh_recieve_input() {
    static uint64_t last_blink_ms = 0;
    
    cmd_ready = 0;
    while (!cmd_ready) {
        sh_key_update(keyboard_dequeue());
        if (system_clock_ms < last_blink_ms + CURSOR_BLINK_DURATION_MS) continue;
        last_blink_ms = system_clock_ms;
        sh_draw_cursor();
    }
}

uint8_t sh_exit() {
    shell_terminated = 1;
    return 0;
}

uint8_t sh_clear() {
    kp_clear();
    memset(vterm_buf, 0, cursor_idx);
    cursor_idx = 0;
    return 0;
}

int sh_execute_command(char* cmd, int argc, char** argv) {
    if (strcmp(cmd, "exit") == 0) return sh_exit();
    if (strcmp(cmd, "c") == 0) return sh_clear();
    if (strcmp(cmd, "echo") == 0) return sh_echo(argc, argv);
    if (strcmp(cmd, "x") == 0) return sh_x(argc, argv);

    return -1;
}

void sh_process_command() {
    char cmd_buf[MAX_CMD_LEN + 1];
    memset(cmd_buf, 0, MAX_CMD_LEN + 1);
    
    char* argv[MAX_ARGS + 1];
    memset(argv, 0, (MAX_ARGS + 1) * sizeof(char*));

    if (vterm_buf[cmd_buf_idx] == '\0') return;
    cursor_idx += strlen(vterm_buf + cursor_idx);

    memcpy(cmd_buf, vterm_buf + cmd_buf_idx, MAX_CMD_LEN);

    int argc = 1;
    argv[0] = cmd_buf;
    for (int c = 0; argc < MAX_ARGS && cmd_buf[c]; c++) {
        if (cmd_buf[c] != ' ') continue;
        cmd_buf[c] = '\0';
        argv[argc] = cmd_buf + c + 1;
        argc++;
    }

    if (sh_execute_command(cmd_buf, argc, argv) != -1) return;

    sh_printf("\n%s: Command not found.  Try again.", cmd_buf);
    sh_draw_frame();
}

void sh_main() {
    kp_clear();

    keyboard_request_input();

    sh_printf("Welcome.\n");

    while (!shell_terminated) {
        sh_printf("\n> ");

        cmd_buf_idx = cursor_idx;

        sh_draw_frame();
        sh_recieve_input();
        sh_process_command();
    }
    
    keyboard_halt_input();
    kp_clear();
}
