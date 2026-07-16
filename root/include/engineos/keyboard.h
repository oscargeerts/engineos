#pragma once

#include <stddef.h>
#include <stdint.h>

#define KEYBOARD_MAX_QUEUE_LEN 0x400

#define NUM_CODES 89
#define NUM_EXT_CODES 94

#define NUM_KEYS 0x80

#define KEY_RELEASED 0x80

#define KEY_NONE 0x0
#define KEY_BACKTICK 0x1
#define KEY_1 0x2
#define KEY_2 0x3
#define KEY_3 0x4
#define KEY_4 0x5
#define KEY_5 0x6
#define KEY_6 0x7
#define KEY_7 0x8
#define KEY_8 0x9
#define KEY_9 0xa
#define KEY_0 0xb
#define KEY_MINUS 0xc
#define KEY_EQUALS 0xd
#define KEY_BACKSPACE 0xe
#define KEY_TAB 0xf
#define KEY_Q 0x10
#define KEY_W 0x11
#define KEY_E 0x12
#define KEY_R 0x13
#define KEY_T 0x14
#define KEY_Y 0x15
#define KEY_U 0x16
#define KEY_I 0x17
#define KEY_O 0x18
#define KEY_P 0x19
#define KEY_OPEN_SQUARE_BRACKET 0x1a
#define KEY_CLOSE_SQUARE_BRACKET 0x1b
#define KEY_BACKSLASH 0x1c
#define KEY_A 0x1d
#define KEY_S 0x1e
#define KEY_D 0x1f
#define KEY_F 0x20
#define KEY_G 0x21
#define KEY_H 0x22
#define KEY_J 0x23
#define KEY_K 0x24
#define KEY_L 0x25
#define KEY_SEMICOLON 0x26
#define KEY_APOSTROPHE 0x27
#define KEY_ENTER 0x28
#define KEY_Z 0x29
#define KEY_X 0x2a
#define KEY_C 0x2b
#define KEY_V 0x2c
#define KEY_B 0x2d
#define KEY_N 0x2e
#define KEY_M 0x2f
#define KEY_COMMA 0x30
#define KEY_FULL_STOP 0x31
#define KEY_FORWARDSLASH 0x32
#define KEY_SPACEBAR 0x33
#define KEY_NP_FORWARDSLASH 0x34
#define KEY_NP_ASTERISK 0x35
#define KEY_NP_MINUS 0x36
#define KEY_NP_PLUS 0x37
#define KEY_NP_ENTER 0x38
#define KEY_NP_FULL_STOP 0x39
#define KEY_NP_0 0x3a
#define KEY_NP_1 0x3b
#define KEY_NP_2 0x3c
#define KEY_NP_3 0x3d
#define KEY_NP_4 0x3e
#define KEY_NP_5 0x3f
#define KEY_NP_6 0x40
#define KEY_NP_7 0x41
#define KEY_NP_8 0x42
#define KEY_NP_9 0x43

#define KEY_ESC 0x44
#define KEY_F1 0x45
#define KEY_F2 0x46
#define KEY_F3 0x47
#define KEY_F4 0x48
#define KEY_F5 0x49
#define KEY_F6 0x4a
#define KEY_F7 0x4b
#define KEY_F8 0x4c
#define KEY_F9 0x4d
#define KEY_F10 0x4e
#define KEY_F11 0x4f
#define KEY_F12 0x50
#define KEY_PRINT_SCREEN 0x51
#define KEY_SCROLL_LOCK 0x52
#define KEY_PAUSE_BREAK 0x53
#define KEY_INSERT 0x54
#define KEY_HOME 0x55
#define KEY_PAGE_UP 0x56
#define KEY_NUM_LOCK 0x57
#define KEY_DELETE 0x58
#define KEY_END 0x59
#define KEY_PAGE_DOWN 0x5a
#define KEY_CAPS_LOCK 0x5b
#define KEY_LSHIFT 0x5c
#define KEY_RSHIFT 0x5d
#define KEY_LCTRL 0x5e
#define KEY_SUPER 0x5f
#define KEY_LALT 0x60
#define KEY_RALT 0x61
#define KEY_FN 0x62
#define KEY_APPS 0x63
#define KEY_RCTRL 0x64
#define KEY_UP 0x65
#define KEY_DOWN 0x66
#define KEY_LEFT 0x67
#define KEY_RIGHT 0x68

#define NUM_CHAR_KEYS KEY_ESC
#define IS_CKEY(key) ((key) >= KEY_ESC)

typedef union {
    uint8_t raw;
    struct {
        uint8_t pressed:1;
        uint8_t:7;
    };
} key_state_t;

typedef struct keyboard keyboard_t;
struct keyboard {
    const char* key_char_table;

    key_state_t* state;
    uint8_t* queue;

    size_t* queue_tail;
    uint8_t* accept_keyboard_input;

    char (*key_get_char)(keyboard_t* kb, uint8_t key);
    uint8_t (*keyboard_dequeue)(keyboard_t* kb);
};

keyboard_t* map_keyboard();
void unmap_keyboard(keyboard_t* keyboard);
