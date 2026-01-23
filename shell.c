#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "keyboard.h"

#include "shell.h"

volatile uint8_t cmd_ready = 0;
static uint64_t cmd_buf_idx = 0;
static char cmd_buf[MAX_CMD_CHARS];

void sh_clear_cmd_buf() {
    memset(cmd_buf, 0, MAX_CMD_CHARS);
    cmd_buf_idx = 0;
    cmd_ready = 0;
}

// Called by Keyboard ISR
void sh_key_update(uint8_t key, uint8_t key_released) {
    if (key_released) return;
    if (key & IS_CONTROL_KEY) return; // TODO
    if (key == KEY_ENTER) {cmd_ready = 1; return;}

    char key_char = key_get_char(key);
    
    kp_putc(key_char);

    cmd_buf[cmd_buf_idx] = key_char;
    if (key_char == '\b') cmd_buf[cmd_buf_idx] = '\0';

    cmd_buf_idx++;
}

void sh_recieve_input() {
    while (!cmd_ready);
}

void sh_process_command() {
    if (cmd_buf[0] == '\0') {sh_clear_cmd_buf(); return;}
    // TODO
    kp_newline();
    kp_printf(cmd_buf);

    sh_clear_cmd_buf();
}

void sh_main() {
    kp_clear();
    kp_set_pos(0, 0);

    kp_printf("Welcome.\n");

    for (;;) {
        kp_printf("\n> ");

        sh_recieve_input();
        sh_process_command();
    }
}
