#pragma once

#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"

#define MAX_CMD_CHARS 256
#define KEY_QUEUE_LEN 1024

void sh_clear_cmd_buf();
void sh_key_update(uint8_t key, uint8_t key_released);
void sh_recieve_input();
void sh_process_command();
void sh_main();
