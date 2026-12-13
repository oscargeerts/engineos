#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

#include "shell.h"
#include "shutils.h"

#include "../kernel/config.h"
#include "../kernel/display.h"
#include "../kernel/kernel.h"
#include "../kernel/macros.h"
#include "../kernel/memory.h"
#include "../kernel/print.h"
#include "../kernel/tty.h"

#include "../arch/x86/time.h"
#include "../arch/x86/syscall.h"
#include "../arch/x86/vmm.h"

#include "../drivers/ps2.h"
#include "../drivers/usb/hid.h"
#include "../drivers/usb/xhc.h"

#include "../fs/ext4.h"

static void sh_key_update(uint8_t key);
static void sh_handle_control_keys(uint8_t key);
static void sh_backspace();

static void sh_add_cmd_to_history(char* cmd_buf);
static void sh_history_access(size_t idx);
static void sh_history_prev();
static void sh_history_next();

static void sh_scroll_vterm_buffer();

static size_t sh_find_frame_idx();
static void sh_get_cursor_draw_pos(size_t* x, size_t* y);
static void sh_draw_frame();

static void sh_handle_key_presses();
static void sh_recieve_input();

static int sh_exit();
static void sh_clear();

static int sh_execute_command(char* cmd, int argc, char** argv);
static void sh_process_command(char* cmd);

extern font_t* font;

static char* vterm_buf = NULL;
static size_t cursor_idx = 0;
static size_t cmd_buf_idx = 0;

static char* cmd_history = NULL;
static size_t cmd_history_size = 0;
static size_t history_idx = 0;

static char wd[MAX_CMD_LEN];

static int scroll_lines = 0;

static volatile uint8_t sh_terminated = 0;
static volatile uint8_t sh_cmd_ready = 0;

static void sh_key_update(uint8_t key) {
    if (key == KEY_NONE) return;

    tty.disable_cursor(&tty, framebuffer);

    if (key_get_char(&keyboard, key) == '\0') {sh_handle_control_keys(key); goto done;}

    scroll_lines = 0;

    if (key == KEY_BACKSPACE) {sh_backspace(); goto done;}
    if ((key == KEY_ENTER || key == KEY_NP_ENTER) && !sh_cmd_ready) {sh_cmd_ready = 1; goto done;}

    if (vterm_buf[cursor_idx] != '\0') strmove(vterm_buf + cursor_idx + 1, vterm_buf + cursor_idx);
    vterm_buf[cursor_idx] = key_get_char(&keyboard, key);

    cursor_idx++;
done:
    sh_draw_frame();
    tty.enable_cursor(&tty, framebuffer);
}

static void sh_handle_control_keys(uint8_t key) {
    switch (key) {
        case KEY_DELETE:
            if (vterm_buf[cursor_idx] == '\0') return;
            strmove(vterm_buf + cursor_idx, vterm_buf + cursor_idx + 1);
            break;
        case KEY_LEFT:
            if (cursor_idx > cmd_buf_idx) cursor_idx--;
            break;
        case KEY_RIGHT:
            if (vterm_buf[cursor_idx] != '\0') cursor_idx++;
            break;
        case KEY_UP:
            sh_history_prev();
            break;
        case KEY_DOWN:
            sh_history_next();
            break;
        case KEY_PAGE_DOWN:
            scroll_lines -= 5;
            if (scroll_lines < 0) scroll_lines = 0;
            break;
        case KEY_PAGE_UP:
            if (sh_find_frame_idx() != 0) scroll_lines += 5;
            break;
    }
}

static void sh_backspace() {
    if (cursor_idx == cmd_buf_idx) return;

    strmove(vterm_buf + cursor_idx - 1, vterm_buf + cursor_idx);

    cursor_idx--;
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

static void sh_history_access(size_t idx) {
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
    size_t exceed_amount = cursor_idx - VTERM_BUF_SIZE;

    memmove(vterm_buf, vterm_buf + exceed_amount, VTERM_BUF_SIZE);
    memset(vterm_buf + VTERM_BUF_SIZE, 0, exceed_amount);

    cmd_buf_idx -= exceed_amount;
    cursor_idx -= exceed_amount;
}

void sh_printf(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    size_t old_idx = cursor_idx;
    cursor_idx += vsprintf(vterm_buf + cursor_idx, fmt, args);

    for (size_t i = old_idx; i < cursor_idx; i++) {
        if (vterm_buf[i] != '\r') continue;

        size_t line_start = i;
        while (vterm_buf[line_start - 1] != '\n') line_start--;

        memmove(vterm_buf + line_start, vterm_buf + i + 1, strlen(vterm_buf + i) + 1);
        cursor_idx -= (i + 1 - line_start);
        i = line_start;
    }

    if (cursor_idx >= VTERM_BUF_SIZE) sh_scroll_vterm_buffer();

    sh_draw_frame();
}

void sh_printf_no_draw(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);

    size_t old_idx = cursor_idx;
    cursor_idx += vsprintf(vterm_buf + cursor_idx, fmt, args);

    for (size_t i = old_idx; i < cursor_idx; i++) {
        if (vterm_buf[i] != '\r') continue;

        size_t line_start = i;
        while (vterm_buf[line_start - 1] != '\n') line_start--;

        memmove(vterm_buf + line_start, vterm_buf + i + 1, strlen(vterm_buf + i) + 1);
        cursor_idx -= (i + 1 - line_start);
        i = line_start;
    }

    if (cursor_idx >= VTERM_BUF_SIZE) sh_scroll_vterm_buffer();
}

static size_t sh_find_frame_idx() {
    size_t num_newlines = 0;
    size_t idx;
    for (idx = cursor_idx; idx > 0 && num_newlines < tty.mode->rows + scroll_lines; idx--) {
        if (vterm_buf[idx] == '\n') num_newlines++;
    }

    // Place idx at leftmost corner of frame i.e. after the final newline found (unless idx == 0)
    if (num_newlines == tty.mode->rows + scroll_lines) idx += 2;

    return idx;
}

static void sh_draw_frame() {
    size_t idx = sh_find_frame_idx();
    size_t cursor_x = 0, cursor_y = 0, y;

    for (y = 0; y < tty.mode->rows && vterm_buf[idx] != '\0'; y++, idx++) {
        size_t x;
        for (x = 0; x < tty.mode->cols && vterm_buf[idx] != '\0' && vterm_buf[idx] != '\n'; x++, idx++) {
            tty.putc_at_pos(&tty, framebuffer, vterm_buf[idx], x, y);
            if (idx < cursor_idx) cursor_x = x + 1;
        }
        for (; x < tty.mode->cols; x++) {
            tty.putc_at_pos(&tty, framebuffer, ' ', x, y);
        }
        cursor_y = y;
    }
    for (; y < tty.mode->rows; y++) {
        for (size_t x = 0; x < tty.mode->cols; x++) {
            tty.putc_at_pos(&tty, framebuffer, ' ', x, y);
        }
    }

    if (cursor_x == tty.mode->cols) {
        cursor_x = 0;
        cursor_y++;
    }

    tty.set_cursor_draw_pos(&tty, cursor_x, cursor_y);
}

static void sh_handle_key_presses() {
    static size_t repeat_at_tsc;
    static uint8_t repeat_key;
    if (repeat_key && rdtsc() >= repeat_at_tsc) {
        repeat_at_tsc = rdtsc() + ms_to_cycles(KEY_REPEAT_RATE_MS);
        sh_key_update(repeat_key);
    }

    static kb_state_t prev_state;
    usb_keyboard_boot_report_t event = keyboard_dequeue(&keyboard);
    if (event.rsvd == 0) return;

    outer: for (int i = 0; i < USB_HID_BOOT_NUM_KEYS; i++) {
        for (int j = 0; j < USB_HID_BOOT_NUM_KEYS; j++) {
            if (event.keys[i] == prev_state.event.keys[j]) continue outer;
        }

        sh_key_update(event.keys[i]);

        repeat_key = (event.keys[i] != KEY_ENTER) ? event.keys[i] : KEY_NONE;
        repeat_at_tsc = rdtsc() + ms_to_cycles(KEY_REPEAT_DELAY_MS);
    }

    prev_state.event = event;

    // Stop key repeating if it has been released
    for (int i = 0; i < USB_HID_BOOT_NUM_KEYS; i++) {
        if (event.keys[i] == repeat_key) return;
    }
    repeat_key = 0;
}

static void sh_recieve_input() {
    size_t last_blink_ms = 0;

    sh_cmd_ready = 0;
    while (!sh_cmd_ready) {
        sh_handle_key_presses();

        sh_draw_frame();

        if (system_clock_ms() < last_blink_ms + CURSOR_BLINK_DURATION_MS) continue;

        last_blink_ms = system_clock_ms();
        tty.toggle_cursor(&tty, framebuffer);
    }
    tty_disable_cursor(&tty, framebuffer);
}

static int sh_exit() {
    sh_terminated = 1;
    return 0;
}

static void sh_clear() {
    tty.clear(&tty, framebuffer);
    memset(vterm_buf, 0, VTERM_BUF_SIZE + VTERM_PADDING);
    cursor_idx = 0;
}

static int sh_execute_command(char* cmd, int argc, char** argv) {
    if (strcmp(cmd, "exit") == 0 || strcmp(cmd, "q") == 0) return sh_exit();
    if (strcmp(cmd, "reboot") == 0) sys_reboot();
    if (strcmp(cmd, "c") == 0) {sh_clear(); return 0;}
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

    return sys_exec(path_buf, argc, argv);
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
    for (size_t c = 0; argc < MAX_ARGS && cmd_buf[c]; c++) {
        if (cmd_buf[c] != ' ') continue;

        cmd_buf[c] = '\0';
        argv[argc] = cmd_buf + c + 1;
        argc++;
    }

    sh_printf("\n");

    if (sh_execute_command(cmd_buf, argc, argv) != SH_NOT_FOUND) return;

    sh_printf("%s: Command not found.  Try again.\n", cmd_buf);
    kernel_log("Shell: %s: Command not found.", cmd_buf);
}

int sh_main(void*) {
    kernel_log("Shell: Starting.");

    spin_while(!ext4_is_initialised);

#if PS2
    spin_while(!PS2_is_initialised);
    PS2_request_input();
#else
    spin_while(!usb_kbd_initialised);
    keyboard_request_input();
#endif

    vterm_buf = VMM_alloc_pages(num_pages(VTERM_BUF_SIZE + VTERM_PADDING), PAGE_SIZE_4KB);
    memset(vterm_buf, 0, VTERM_BUF_SIZE + VTERM_PADDING);
    cmd_history = VMM_alloc_pages(num_pages(MAX_CMD_LEN * MAX_CMD_HISTORY), PAGE_SIZE_4KB);
    memset(cmd_history, 0, MAX_CMD_LEN * MAX_CMD_HISTORY);

    sh_set_wd("/");

    sh_printf_no_draw("Welcome. Booted in %tms\n\n", system_clock_ms());

    while (!sh_terminated) {
        sh_printf("system:%s# ", wd);

        cmd_buf_idx = cursor_idx;

        sh_recieve_input();
        sh_process_command(vterm_buf + cmd_buf_idx);
    }

    kernel_log("Shell: Exiting.");

    keyboard_halt_input();
    tty.clear(&tty, framebuffer);

    shutdown();
}
