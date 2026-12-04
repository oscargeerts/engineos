#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../kernel/tty.h"

#define CURSOR_BLINK_DURATION_MS 400

#define MAX_CMD_LEN 256
#define MAX_CMD_HISTORY 256

#define MAX_VTERM_ROWS 800
#define VTERM_BUF_SIZE (MAX_VTERM_ROWS*TTY_MAX_COLS)
#define VTERM_PADDING 0x1000

#define MAX_ARGS 16

#define SH_NOT_FOUND -2

#define KEY_REPEAT_DELAY_MS 150
#define KEY_REPEAT_RATE_MS 25

void sh_clear_current_line();

void sh_set_wd(const char* new_wd);
char* sh_get_wd();

void sh_printf(const char* fmt, ...);
void sh_printf_no_draw(const char* fmt, ...);

int sh_main(void*);
