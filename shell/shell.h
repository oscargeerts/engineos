#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../fs/exfat.h"

#define CURSOR_HEIGHT 11
#define CURSOR_BLINK_DURATION_MS 400

#define MAX_CMD_LEN 256
#define MAX_CMD_HISTORY 256

#define MAX_WD_LEN 1024

#define MAX_VTERM_ROWS 800
#define VTERM_BUF_SIZE (MAX_VTERM_ROWS*KP_COLS)
#define VTERM_PADDING 0x1000

#define MAX_ARGS 16

typedef struct __attribute__((packed)){
    ef_file_t file;
    char path[MAX_WD_LEN];
} sh_wd_t;

void sh_key_update(uint8_t key);
void sh_handle_control_keys(uint8_t key);
void sh_backspace();
void sh_clear_current_line();

void sh_set_wd(sh_wd_t new_wd);
sh_wd_t sh_get_wd();

void sh_add_cmd_to_history();
void sh_history_access(uint64_t idx);
void sh_history_prev();
void sh_history_next();

void sh_scroll_vterm_buffer();

void sh_printf(const char* fmt, ...);
void sh_printf_no_draw(const char* fmt, ...);

uint64_t sh_find_frame_idx();
void sh_get_cursor_draw_pos(uint64_t* x, uint64_t* y);
void sh_draw_cursor();
void sh_draw_frame();

void sh_recieve_input();

uint8_t sh_exit();
uint8_t sh_clear();

int sh_execute_command(char* cmd, int argc, char** argv);
void sh_process_command();
void sh_main();
