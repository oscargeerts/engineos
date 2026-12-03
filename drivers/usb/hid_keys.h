#pragma once

#include <stdint.h>

#define NUM_KEYS 256

// Bitfield entries
#define KEY_LCTRL 0x01
#define KEY_LSHIFT 0x02
#define KEY_LALT 0x04
#define KEY_LSUPER 0x08
#define KEY_RCTRL 0x10
#define KEY_RSHIFT 0x20
#define KEY_RALT 0x40
#define KEY_RSUPER 0x80

#define KEY_NONE 0x00
#define KEY_ERROR_ROLLOVER 0x1
#define KEY_ERROR_POST_FAIL 0x2
#define KEY_ERROR_UNDEFINED 0x3

#define KEY_A 0x04
#define KEY_B 0x05
#define KEY_C 0x06
#define KEY_D 0x07
#define KEY_E 0x08
#define KEY_F 0x09
#define KEY_G 0x0a
#define KEY_H 0x0b
#define KEY_I 0x0c
#define KEY_J 0x0d
#define KEY_K 0x0e
#define KEY_L 0x0f
#define KEY_M 0x10
#define KEY_N 0x11
#define KEY_O 0x12
#define KEY_P 0x13
#define KEY_Q 0x14
#define KEY_R 0x15
#define KEY_S 0x16
#define KEY_T 0x17
#define KEY_U 0x18
#define KEY_V 0x19
#define KEY_W 0x1a
#define KEY_X 0x1b
#define KEY_Y 0x1c
#define KEY_Z 0x1d
#define KEY_1 0x1e
#define KEY_2 0x1f
#define KEY_3 0x20
#define KEY_4 0x21
#define KEY_5 0x22
#define KEY_6 0x23
#define KEY_7 0x24
#define KEY_8 0x25
#define KEY_9 0x26
#define KEY_0 0x27
#define KEY_ENTER 0x28
#define KEY_ESC 0x29
#define KEY_BACKSPACE 0x2a
#define KEY_TAB 0x2b
#define KEY_SPACE 0x2c
#define KEY_MINUS 0x2d
#define KEY_EQUALS 0x2e
#define KEY_OPEN_SQUARE_BRACKET 0x2f
#define KEY_CLOSE_SQUARE_BRACKET 0x30
#define KEY_BACKSLASH 0x31
#define KEY_SEMICOLON 0x33
#define KEY_APOSTROPHE 0x34
#define KEY_BACKTICK 0x35
#define KEY_COMMA 0x36
#define KEY_FULL_STOP 0x37
#define KEY_FORWARD_SLASH 0x38
#define KEY_CAPS_LOCK 0x39
#define KEY_F1 0x3a
#define KEY_F2 0x3b
#define KEY_F3 0x3c
#define KEY_F4 0x3d
#define KEY_F5 0x3e
#define KEY_F6 0x3f
#define KEY_F7 0x40
#define KEY_F8 0x41
#define KEY_F9 0x42
#define KEY_F10 0x43
#define KEY_F11 0x44
#define KEY_F12 0x45
#define KEY_PRINT_SCREEN 0x46
#define KEY_SCROLL_LOCK 0x47
#define KEY_PAUSE_BREAK 0x48
#define KEY_INSERT 0x49
#define KEY_HOME 0x4a
#define KEY_PAGE_UP 0x4b
#define KEY_DELETE 0x4c
#define KEY_END 0x4d
#define KEY_PAGE_DOWN 0x4e
#define KEY_RIGHT 0x4f
#define KEY_LEFT 0x50
#define KEY_DOWN 0x51
#define KEY_UP 0x52
#define KEY_NUM_LOCK 0x53
#define KEY_NP_FORWARDSLASH 0x54
#define KEY_NP_ASTERISK 0x55
#define KEY_NP_MINUS 0x56
#define KEY_NP_PLUS 0x57
#define KEY_NP_ENTER 0x58
#define KEY_NP_1 0x59
#define KEY_NP_2 0x5a
#define KEY_NP_3 0x5b
#define KEY_NP_4 0x5c
#define KEY_NP_5 0x5d
#define KEY_NP_6 0x5e
#define KEY_NP_7 0x5f
#define KEY_NP_8 0x60
#define KEY_NP_9 0x61
#define KEY_NP_0 0x62
#define KEY_NP_FULL_STOP 0x63
#define KEY_APPS 0x65

typedef union {
    uint64_t raw;
    struct {
        uint8_t left_ctrl:1;
        uint8_t left_shift:1;
        uint8_t left_alt:1;
        uint8_t left_super:1;
        uint8_t right_ctrl:1;
        uint8_t right_shift:1;
        uint8_t right_alt:1;
        uint8_t right_super:1;

        uint8_t rsvd;

        uint8_t keys[6];
    };
} usb_keyboard_boot_report_t;
