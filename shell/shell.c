#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "shell.h"
#include "shutils.h"

#include "../kernel/debug.h"
#include "../kernel/kernel.h"
#include "../kernel/memory.h"
#include "../kernel/print.h"

#include "../arch/x86/time.h"
#include "../arch/x86/syscall.h"

#include "../drivers/bga.h"
#include "../drivers/ps2.h"

#define DEBUG_SHELL 0

#if !QEMU
#undef DEBUG_SHELL
#define DEBUG_SHELL 1
#endif

#if DEBUG_SHELL
#define SHELL_ROWS VGA_ROWS
#define SHELL_COLS VGA_COLS
#define sh_putc_at_pos(chr, x, y) vga_putc_at_pos(chr, x, y);
#define sh_clear_screen() vga_clear()
#else
#define SHELL_ROWS KP_ROWS
#define SHELL_COLS KP_COLS
#define sh_putc_at_pos(chr, x, y) kp_putc_at_pos(chr, x, y);
#define sh_clear_screen() kp_clear()
#endif

static void sh_key_update(uint8_t key);
static void sh_handle_control_keys(uint8_t key);
static void sh_backspace();

static void sh_add_cmd_to_history(char* cmd_buf);
static void sh_history_access(uint64_t idx);
static void sh_history_prev();
static void sh_history_next();

static void sh_scroll_vterm_buffer();

static uint64_t sh_find_frame_idx();
static void sh_get_cursor_draw_pos(uint64_t* x, uint64_t* y);
static void sh_draw_cursor();
static void sh_draw_frame();

extern font_t* font;

static char vterm_buf[VTERM_BUF_SIZE + VTERM_PADDING];
static uint64_t cursor_idx = 0;
static uint64_t cmd_buf_idx = 0;

static char cmd_history[MAX_CMD_LEN * MAX_CMD_HISTORY];
static uint64_t cmd_history_size = 0;
static uint64_t history_idx = 0;

static char wd[MAX_CMD_LEN];

static int scroll_lines = 0;

static volatile uint8_t sh_terminated = 0;
static volatile uint8_t sh_cmd_ready = 0;
static volatile uint8_t sh_cursor_on = 0;

static void sh_key_update(uint8_t key) {
    if (key == KEY_NONE) return;
    if (key & KEY_RELEASED) return;

    if (sh_cursor_on) sh_draw_cursor();
    if (key & IS_CONTROL_KEY) {sh_handle_control_keys(key); return;}

    scroll_lines = 0;

    if (key == KEY_BACKSPACE) {sh_backspace(); return;}
    if (key == KEY_ENTER && !sh_cmd_ready) {sh_cmd_ready = 1; return;}

    if (vterm_buf[cursor_idx] != '\0') strmove(vterm_buf + cursor_idx + 1, vterm_buf + cursor_idx);
    vterm_buf[cursor_idx] = key_get_char(key);

    cursor_idx++;
    sh_draw_frame();
    sh_draw_cursor();
}

static void sh_handle_control_keys(uint8_t key) {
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
        case CKEY_UP:
            sh_history_prev();
            break;
        case CKEY_DOWN:
            sh_history_next();
            break;
        case CKEY_PAGE_DOWN:
            scroll_lines -= 5;
            if (scroll_lines < 0) scroll_lines = 0;
            break;
        case CKEY_PAGE_UP:
            if (sh_find_frame_idx() != 0) scroll_lines += 5;
            break;
    }

    sh_draw_frame();
    sh_draw_cursor();
}

static void sh_backspace() {
    if (cursor_idx == cmd_buf_idx) return;

    strmove(vterm_buf + cursor_idx - 1, vterm_buf + cursor_idx);

    sh_draw_frame();
    cursor_idx--;
}

void sh_clear_current_line() {
    while (vterm_buf[cursor_idx - 1] != '\n' && cursor_idx > 0) {
        vterm_buf[--cursor_idx] = '\0';
    }
    sh_draw_frame();
}

void sh_set_wd(const char* new_wd) {
    strmove(wd, new_wd);
    kernel_log("Shell: Set working directory to \"%s\".", wd);
}

char* sh_get_wd() {
    return wd;
}

static void sh_add_cmd_to_history(char* cmd_buf) {
    if (cmd_history_size >= MAX_CMD_HISTORY) {
        memmove(cmd_history,
                cmd_history + MAX_CMD_LEN,
                (MAX_CMD_HISTORY - 1) * MAX_CMD_LEN);
        cmd_history_size--;
    }

    memcpy(cmd_history + MAX_CMD_LEN * cmd_history_size, cmd_buf, MAX_CMD_LEN);

    cmd_history_size++;
    history_idx = cmd_history_size;
}

static void sh_history_access(uint64_t idx) {
    static char curr_cmd_buf[MAX_CMD_LEN];

    if (history_idx == cmd_history_size) {
        memcpy(curr_cmd_buf, vterm_buf + cmd_buf_idx, MAX_CMD_LEN);
    }

    cursor_idx = cmd_buf_idx;
    memcpy(vterm_buf + cmd_buf_idx, cmd_history + idx * MAX_CMD_LEN, MAX_CMD_LEN);

    if (idx == cmd_history_size) {
        memcpy(vterm_buf + cmd_buf_idx, curr_cmd_buf, MAX_CMD_LEN);
    }

    cursor_idx += strlen(vterm_buf + cmd_buf_idx);
    history_idx = idx;
}

static void sh_history_prev() {
    if (history_idx == 0) return;

    sh_history_access(history_idx - 1);
}

static void sh_history_next() {
    if (history_idx == cmd_history_size) return;

    sh_history_access(history_idx + 1);
}

static void sh_scroll_vterm_buffer() {
    uint64_t exceed_amount = cursor_idx - VTERM_BUF_SIZE;

    memmove(vterm_buf, vterm_buf + exceed_amount, VTERM_BUF_SIZE);
    memset(vterm_buf + VTERM_BUF_SIZE, 0, exceed_amount);

    cmd_buf_idx -= exceed_amount;
    cursor_idx -= exceed_amount;
}

void sh_printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    cursor_idx += vsprintf(vterm_buf + cursor_idx, fmt, args);

    if (cursor_idx >= VTERM_BUF_SIZE) sh_scroll_vterm_buffer();

    sh_draw_frame();
}

void sh_printf_no_draw(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    cursor_idx += vsprintf(vterm_buf + cursor_idx, fmt, args);

    if (cursor_idx >= VTERM_BUF_SIZE) sh_scroll_vterm_buffer();
}

static uint64_t sh_find_frame_idx() {
    int num_newlines = 0;
    uint64_t idx;
    for (idx = cursor_idx; idx > 0 && num_newlines < SHELL_ROWS + scroll_lines; idx--) {
        if (vterm_buf[idx] == '\n') num_newlines++;
    }

    if (num_newlines == SHELL_ROWS + scroll_lines) idx += 2;
    return idx;
}

static void sh_get_cursor_draw_pos(uint64_t* pos_x, uint64_t* pos_y) {
    uint64_t x = 0, y = 0;

    for (uint64_t idx = sh_find_frame_idx(); idx < cursor_idx && vterm_buf[idx]; idx++) {
        switch (vterm_buf[idx]) {
            case '\n': x = 0; y++; break;
            case '\t': x +=  4 - (x % 4); break;
            default: x++;
        }

        if (x == SHELL_COLS) {
            x = 0;
            y++;
        }
    }

    *pos_x = x;
    *pos_y = y;
}

static void sh_draw_cursor() {
    if (scroll_lines != 0) return;

    uint64_t cursor_draw_x = 0, cursor_draw_y = 0;
    sh_get_cursor_draw_pos(&cursor_draw_x, &cursor_draw_y);

#if DEBUG_SHELL
    vga_update_cursor(cursor_draw_x, cursor_draw_y);
#else
    uint64_t fb_offset = kp_get_position_fb_offset(cursor_draw_x, cursor_draw_y);

    for (uint32_t i = font->glyph_height - CURSOR_HEIGHT; i < font->glyph_height; i++) {
        for (uint32_t j = 0; j < font->glyph_width; j++) {
            framebuffer[XRES * i + fb_offset + j] = ~framebuffer[XRES * i + fb_offset + j];
        }
    }

    sh_cursor_on ^= 1;
#endif
}

static void sh_draw_frame() {
    uint64_t idx = sh_find_frame_idx();

    for (int y = 0; y < SHELL_ROWS && vterm_buf[idx] != '\0'; y++, idx++) {
        int x;
        for (x = 0; x < SHELL_COLS && vterm_buf[idx] != '\0' && vterm_buf[idx] != '\n'; x++, idx++) {
            sh_putc_at_pos(vterm_buf[idx], x, y);
        }
        for (; x < SHELL_COLS; x++) {
            sh_putc_at_pos(' ', x, y);
        }
    }
}

static void sh_recieve_input() {
    uint64_t last_blink_ms = 0;

    sh_cmd_ready = 0;
    while (!sh_cmd_ready) {
        sh_key_update(keyboard_dequeue());

        if (system_clock_ms < last_blink_ms + CURSOR_BLINK_DURATION_MS) continue;

        last_blink_ms = system_clock_ms;
        sh_draw_cursor();
    }
}

static int sh_exit() {
    sh_terminated = 1;
    return 0;
}

static void sh_clear() {
    sh_clear_screen();
    memset(vterm_buf, 0, sizeof(vterm_buf));
    cursor_idx = 0;
}

static int sh_execute_command(char* cmd, int argc, char** argv) {
    if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "q") == 0) return sh_exit();
    if (strcmp(cmd, "reboot") == 0) reboot();
    if (strcmp(cmd, "c") == 0) sh_clear();
    if (strcmp(cmd, "cd") == 0) return sh_cd(argc, argv);
    if (strcmp(cmd, "echo") == 0) return sh_echo(argc, argv);
    if (strcmp(cmd, "x") == 0) return sh_x(argc, argv);
    if (strcmp(cmd, "xp") == 0) return sh_xp(argc, argv);
    if (strcmp(cmd, "sleep") == 0) return sh_sleep(argc, argv);
    if (strcmp(cmd, "read") == 0) return sh_read(argc, argv);
    if (strcmp(cmd, "ls") == 0) return sh_ls(argc, argv);
    if (strcmp(cmd, "memset") == 0) return sh_memset(argc, argv);
    if (strcmp(cmd, "memcpy") == 0) return sh_memcpy(argc, argv);
    if (strcmp(cmd, "cmp") == 0) return sh_cmp(argc, argv);
    if (strcmp(cmd, "pciprobe") == 0) return sh_pciprobe(argc, argv);

    char path_buf[MAX_CMD_LEN];
    strcpy(path_buf, "/bin/");
    strcat(path_buf, cmd);
#if QEMU
    return sys_exec(path_buf, argc, argv);
#else
    return SH_NOT_FOUND;
#endif
}

static void sh_process_command(char* cmd) {
    kernel_log("Shell: Recieved command \"%s\".", cmd);

    char cmd_buf[MAX_CMD_LEN + 1];
    memset(cmd_buf, 0, MAX_CMD_LEN + 1);

    char* argv[MAX_ARGS + 1];
    memset(argv, 0, (MAX_ARGS + 1) * sizeof(char*));

    if (*cmd == '\0') {sh_printf("\n"); return;}
    cursor_idx += strlen(vterm_buf + cursor_idx);

    memcpy(cmd_buf, cmd, MAX_CMD_LEN);

    if (strcmp(cmd_buf, cmd_history + (cmd_history_size-1) * MAX_CMD_LEN) != 0) sh_add_cmd_to_history(cmd_buf);
    history_idx = cmd_history_size;

    int argc = 1;
    argv[0] = cmd_buf;
    for (int c = 0; argc < MAX_ARGS && cmd_buf[c]; c++) {
        if (cmd_buf[c] != ' ') continue;

        cmd_buf[c] = '\0';
        argv[argc] = cmd_buf + c + 1;
        argc++;
    }

    sh_printf("\n");

    if (sh_execute_command(cmd_buf, argc, argv) != SH_NOT_FOUND) return;

    sh_printf("%s: Command not found.  Try again.\n", cmd_buf);
    kernel_log("Shell: %s: Command not found.", cmd_buf);
    sh_draw_frame();
}

void sh_main() {
    kernel_log("Shell: Starting.");

#if !DEBUG_SHELL
    BGA_enable();
#endif
    sh_clear_screen();

    keyboard_request_input();

    sh_set_wd("/");

    uint64_t boot_time = system_clock_ms;
    uint64_t boot_seconds = boot_time / 1000;
    char boot_ms_str[4] = {(boot_time / 100 % 10) + '0', (boot_time / 10 % 10) + '0', boot_time % 10 + '0', '\0'};
    sh_printf("Welcome. Booted in %d.%ss\n\n", boot_seconds, boot_ms_str);

    while (!sh_terminated) {
        sh_printf("system:%s# ", wd);

        cmd_buf_idx = cursor_idx;

        sh_draw_frame();
        sh_recieve_input();
        sh_process_command(vterm_buf + cmd_buf_idx);
    }

    kernel_log("Shell: Exiting.");

    keyboard_halt_input();
    sh_clear_screen();

    shutdown();
}
