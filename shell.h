#pragma once

#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"

#define CURSOR_HEIGHT 11

#define MAX_VTERM_ROWS 1024

void sh_key_update(uint8_t key, uint8_t key_released);
void sh_control_update(uint8_t key);
void sh_recieve_input();
void sh_process_command();
void sh_main();
