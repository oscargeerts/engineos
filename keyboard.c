#include <stdint.h>

#include "print.h"
#include "io.h"
#include "memory.h"
#include "interrupts.h"
#include "time.h"
#include "shell.h"

#include "keyboard.h"

const uint8_t keys[NUM_CODES] = {
    KEY_NONE, CKEY_ESC, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, 
    KEY_7, KEY_8, KEY_9, KEY_0, KEY_MINUS, KEY_EQUALS, KEY_BACKSPACE, 
    KEY_TAB, KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I,
    KEY_O, KEY_P, KEY_OPEN_SQUARE_BRACKET, KEY_CLOSE_SQUARE_BRACKET, KEY_ENTER, CKEY_LCTRL, KEY_A, KEY_S,
    KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON,
    KEY_APOSTROPHE, KEY_BACKTICK, CKEY_LSHIFT, KEY_BACKSLASH, KEY_Z, KEY_X, KEY_C, KEY_V,
    KEY_B, KEY_N, KEY_M, KEY_COMMA, KEY_FULL_STOP, KEY_FORWARDSLASH, CKEY_RSHIFT, KEY_NP_ASTERISK,
    CKEY_ALT, KEY_SPACEBAR, CKEY_CAPS_LOCK, CKEY_F1, CKEY_F2, CKEY_F3, CKEY_F4, CKEY_F5,
    CKEY_F6, CKEY_F7, CKEY_F8, CKEY_F9, CKEY_F10, CKEY_NUM_LOCK, KEY_NONE, KEY_NP_7,
    KEY_NP_8, KEY_NP_9, KEY_MINUS, KEY_NP_4, KEY_NP_5, KEY_NP_6, KEY_NP_PLUS, KEY_NP_1,
    KEY_NP_2, KEY_NP_3, KEY_NP_0, CKEY_DELETE, KEY_NONE, KEY_NONE, KEY_NONE, CKEY_F11,
    CKEY_F12
};

const uint8_t ext_keys[NUM_EXT_CODES] = {
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_ENTER, CKEY_RCTRL, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NP_FORWARDSLASH, KEY_NONE, KEY_NONE, 
    CKEY_ALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, CKEY_HOME, 
    CKEY_UP, CKEY_PAGE_UP, KEY_NONE, CKEY_LEFT, KEY_NONE, CKEY_RIGHT, KEY_NONE, CKEY_END, 
    CKEY_DOWN, CKEY_PAGE_DOWN, CKEY_INSERT, CKEY_DELETE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, CKEY_APPS
};

char* keys_str[NUM_CODES] = {
    "KEY_NONE \0", "CKEY_ESC \0", "KEY_1 \0", "KEY_2 \0", "KEY_3 \0", "KEY_4 \0", "KEY_5 \0", "KEY_6 \0",
    "KEY_7 \0", "KEY_8 \0", "KEY_9 \0", "KEY_0 \0", "KEY_MINUS \0", "KEY_EQUALS \0", "KEY_BACKSPACE \0",
    "KEY_TAB \0", "KEY_Q \0", "KEY_W \0", "KEY_E \0", "KEY_R \0", "KEY_T \0", "KEY_Y \0", "KEY_U \0", "KEY_I \0",
    "KEY_O \0", "KEY_P \0", "KEY_OPEN_SQUARE_BRACKET \0", "KEY_CLOSE_SQUARE_BRACKET \0", "KEY_ENTER \0", "CKEY_LCTRL \0", "KEY_A \0", "KEY_S \0",
    "KEY_D \0", "KEY_F \0", "KEY_G \0", "KEY_H \0", "KEY_J \0", "KEY_K \0", "KEY_L \0", "KEY_SEMICOLON \0",
    "KEY_APOSTROPHE \0", "KEY_BACKTICK \0", "CKEY_LSHIFT \0", "KEY_BACKSLASH \0", "KEY_Z \0", "KEY_X \0", "KEY_C \0", "KEY_V \0",
    "KEY_B \0", "KEY_N \0", "KEY_M \0", "KEY_COMMA \0", "KEY_FULL_STOP \0", "KEY_FORWARDSLASH \0", "CKEY_RSHIFT \0", "KEY_NP_ASTERISK \0",
    "CKEY_ALT \0", "KEY_SPACEBAR \0", "CKEY_CAPS_LOCK \0", "CKEY_F1 \0", "CKEY_F2 \0", "CKEY_F3 \0", "CKEY_F4 \0", "CKEY_F5 \0",
    "CKEY_F6 \0", "CKEY_F7 \0", "CKEY_F8 \0", "CKEY_F9 \0", "CKEY_F10 \0", "CKEY_NUM_LOCK \0", "KEY_NONE \0", "KEY_NP_7 \0",
    "KEY_NP_8 \0", "KEY_NP_9 \0", "KEY_MINUS \0", "KEY_NP_4 \0", "KEY_NP_5 \0", "KEY_NP_6 \0", "KEY_NP_PLUS \0", "KEY_NP_1 \0",
    "KEY_NP_2 \0", "KEY_NP_3 \0", "KEY_NP_0 \0", "CKEY_DELETE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "CKEY_F11 \0",
    "CKEY_F12 \0"
};

char* ext_keys_str[NUM_EXT_CODES] = {
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_ENTER \0", "CKEY_RCTRL \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NP_FORWARDSLASH \0", "KEY_NONE \0", "KEY_NONE \0",
    "CKEY_ALT \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "CKEY_HOME \0",
    "CKEY_UP \0", "CKEY_PAGE_UP \0", "KEY_NONE \0", "CKEY_LEFT \0", "KEY_NONE \0", "CKEY_RIGHT \0", "KEY_NONE \0", "CKEY_END \0",
    "CKEY_DOWN \0", "CKEY_PAGE_DOWN \0", "CKEY_INSERT \0", "CKEY_DELETE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0",
    "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "KEY_NONE \0", "CKEY_APPS \0"
};

char* key_idx_to_str[64] = {"KEY_BACKTICK \0", "KEY_1 \0", "KEY_2 \0", "KEY_3 \0", "KEY_4 \0", "KEY_5 \0", "KEY_6 \0", "KEY_7 \0", "KEY_8 \0", "KEY_9 \0", "KEY_0 \0", "KEY_MINUS \0", "KEY_EQUALS \0", "KEY_BACKSPACE \0", "KEY_TAB \0", "KEY_Q \0", "KEY_W \0", "KEY_E \0", "KEY_R \0", "KEY_T \0", "KEY_Y \0", "KEY_U \0", "KEY_I \0", "KEY_O \0", "KEY_P \0", "KEY_OPEN_SQUARE_BRACKET \0", "KEY_CLOSE_SQUARE_BRACKET \0", "KEY_BACKSLASH \0", "KEY_A \0", "KEY_S \0", "KEY_D \0", "KEY_F \0", "KEY_G \0", "KEY_H \0", "KEY_J \0", "KEY_K \0", "KEY_L \0", "KEY_SEMICOLON \0", "KEY_APOSTROPHE \0", "KEY_ENTER \0", "KEY_Z \0", "KEY_X \0", "KEY_C \0", "KEY_V \0", "KEY_B \0", "KEY_N \0", "KEY_M \0", "KEY_COMMA \0", "KEY_FULL_STOP \0", "KEY_FORWARDSLASH \0", "KEY_SPACEBAR \0", "KEY_NP_FORWARDSLASH \0", "KEY_NP_ASTERISK \0", "KEY_NP_PLUS \0", "KEY_NP_0 \0", "KEY_NP_1 \0", "KEY_NP_2 \0", "KEY_NP_3 \0", "KEY_NP_4 \0", "KEY_NP_5 \0", "KEY_NP_6 \0", "KEY_NP_7 \0", "KEY_NP_8 \0", "KEY_NP_9 \0"};
char* ckey_idx_to_str[32] = {"CKEY_ESC \0", "CKEY_F1 \0", "CKEY_F2 \0", "CKEY_F3 \0", "CKEY_F4 \0", "CKEY_F5 \0", "CKEY_F6 \0", "CKEY_F7 \0", "CKEY_F8 \0", "CKEY_F9 \0", "CKEY_F10 \0", "CKEY_F11 \0", "CKEY_F12 \0", "CKEY_SCROLL_LOCK \0", "CKEY_INSERT \0", "CKEY_HOME \0", "CKEY_PAGE_UP \0", "CKEY_NUM_LOCK \0", "CKEY_DELETE \0", "CKEY_END \0", "CKEY_PAGE_DOWN \0", "CKEY_CAPS_LOCK \0", "CKEY_LSHIFT \0", "CKEY_RSHIFT \0", "CKEY_LCTRL \0", "CKEY_ALT \0", "CKEY_APPS \0", "CKEY_RCTRL \0", "CKEY_UP \0", "CKEY_DOWN \0", "CKEY_LEFT \0", "CKEY_RIGHT \0"};

volatile keyboard_state_t keyboard_state = {0, 0};

void PS2_initialise() {
    PS2_send_command_no_resp(PS2_DISABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_DISABLE_SECOND_PORT);

    PS2_set_controller_configuration(0b01000111);
    
    if (PS2_send_command(PS2_TEST_CONTROLLER) != PS2_CONTROLLER_TEST_SUCCESS) {
        kp_printf("Error: PS2 controller test failed.");
        return;
    }

    if (PS2_send_command(PS2_TEST_FIRST_PORT) != 0) {
        kp_printf("Error: PS2 port 1 test failed.");
        return;
    }
    
    if (PS2_send_command(PS2_TEST_SECOND_PORT) != 0) {
        kp_printf("Error: PS2 port 2 failed.");
        return;
    }

    PS2_send_command_no_resp(PS2_ENABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_ENABLE_SECOND_PORT);

    PS2_send_device_command(1, PS2_RESET_DEVICE, 2);
    PS2_send_device_command(2, PS2_RESET_DEVICE, 2);

    PS2_send_device_command(1, KEYBOARD_ENABLE_SCANNING, 1);

    PS2_send_device_command(1, KEYBOARD_SET_RATE_DELAY, 1);
    PS2_send_device_command(1, KEYBOARD_RATE_30HZ | KEYBOARD_DELAY_250MS, 1);

    PIC_unmask(KEYBOARD_IRQ_LINE);
    PIC_unmask(MOUSE_IRQ_LINE);
}

uint8_t PS2_send_command(uint8_t command) {
    outb(PS2_COMMAND, command);
    while (!(inb(PS2_COMMAND)&1));
    return inb(PS2_DATA);
}

void PS2_send_command_no_resp(uint8_t command) {
    outb(PS2_COMMAND, command);
}

void PS2_set_controller_configuration(uint8_t new_config) {
    PS2_send_command_no_resp(PS2_WRITE_CONFIGURATION);
    PS2_send_command_no_resp(new_config);
}

void PS2_send_device_command(uint8_t dev, uint8_t command, uint8_t resp_length) {
    if (dev == 2) PS2_send_command_no_resp(PS2_WRITE_SECOND_PORT);

    outb(PS2_DATA, command);
    for (uint8_t i = 0; i < resp_length; i++) {
        while (!(inb(PS2_COMMAND)&1));
        (void)inb(PS2_DATA);
        //kp_printf("%x\n", inb(PS2_DATA));
    }
}

void print_keyboard_state() {
    __asm__ volatile("cli");

    kp_printf("Chars: ");
    for (int i = 0; i < 64; i++) {
        if (keyboard_state.chars_state >> i & 1) kp_printf(key_idx_to_str[i]);
    }

    kp_printf("\nControl: ");
    for (int i = 0; i < 32; i++) {
        if (keyboard_state.control_state >> i & 1) kp_printf(ckey_idx_to_str[i]);
    }

    kp_newline();

    __asm__ volatile("sti");
}

uint8_t key_pressed(uint8_t key) {
    uint8_t is_control_key = key >> 7 & 1;

    if (is_control_key) return keyboard_state.control_state >> (key & 0x7f) & 1;

    return keyboard_state.chars_state >> key & 1;
}

char key_get_char(uint8_t key) {
    static char key_char[2*NUM_CHAR_KEYS] = "`1234567890-=\b\tqwertyuiop[]\\asdfghjkl;'\nzxcvbnm,./ /*+0123456789~!@#$%^&*()_+\b\tQWERTYUIOP{}|ASDFGHJKL:\"\nZXCVBNM<>? /*0123456789";
    
    if (key & IS_CONTROL_KEY) return '\0';

    if (key_pressed(CKEY_LSHIFT) || key_pressed(CKEY_RSHIFT)) key += NUM_CHAR_KEYS;

    return key_char[key];
}


void update_keyboard_state(uint8_t key, uint8_t released) {
    uint8_t is_control_key = key >> 7 & 1;
    
    if (is_control_key) {
        if (released) {
            keyboard_state.control_state &= ~(1U << (key & 0x7f));
        } else {
            keyboard_state.control_state |= 1U << (key & 0x7f);
        }
    } else {
        if (released) {
            keyboard_state.chars_state &= ~(1ULL << key);
        } else {
            keyboard_state.chars_state |= 1ULL << key;
        }
    }
}

void keyboard_isr_handler() {
    static volatile uint8_t is_multibyte_scancode = 0;

    uint8_t scancode = inb(PS2_DATA);

    if (scancode == 0xfa) goto end;
    if (scancode == 0xe0) {is_multibyte_scancode = 1; goto end;}

    uint8_t offset = scancode & 0x7f;
    uint8_t key = is_multibyte_scancode ? ext_keys[offset] : keys[offset];
    uint8_t is_released = scancode >> 7;

    update_keyboard_state(key, is_released);
    sh_key_update(key, is_released);

    is_multibyte_scancode = 0;
end:
    send_PIC_EOI(KEYBOARD_IRQ_LINE);
    return;
}
