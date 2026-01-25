#pragma once

#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"

#define CURSOR_HEIGHT 11
#define CURSOR_BLINK_DURATION_MS 400

#define MAX_CMD_LEN 256
#define MAX_VTERM_ROWS 1024

#define MAX_ARGS 16

void sh_key_update(uint8_t key, uint8_t key_released);
void sh_handle_control_keys(uint8_t key);
void sh_backspace();

void sh_printf(const char* fmt, ...);
void sh_get_cursor_draw_pos(uint64_t* x, uint64_t* y);
void sh_draw_cursor();
void sh_draw_frame();

void sh_recieve_input();
void sh_process_command();
void sh_main();
