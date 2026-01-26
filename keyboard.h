#pragma once

#include <stdint.h>

#include "interrupts.h"
#include "io.h"
#include "memory.h"
#include "print.h"

#define KEYBOARD_IRQ_LINE 1
#define MOUSE_IRQ_LINE 13
#define PS2_DATA 0x60
#define PS2_COMMAND 0x64

#define PS2_READ_CONFIGURATION 0x20
#define PS2_WRITE_CONFIGURATION 0x21
#define PS2_TEST_CONTROLLER 0xaa
#define PS2_READ_CONTROLLER_PORT 0xd0
#define PS2_WRITE_CONTROLLER_PORT 0xd1
#define PS2_TEST_FIRST_PORT 0xab
#define PS2_TEST_SECOND_PORT 0xa9
#define PS2_ENABLE_FIRST_PORT 0xae
#define PS2_ENABLE_SECOND_PORT 0xa8
#define PS2_DISABLE_FIRST_PORT 0xad
#define PS2_DISABLE_SECOND_PORT 0xa7
#define PS2_WRITE_SECOND_PORT 0xd4
#define KEYBOARD_IDENTIFY 0xf2
#define KEYBOARD_ENABLE_SCANNING 0xf4
#define KEYBOARD_SET_SCAN_CODE 0xf0
#define KEYBOARD_SET_RATE_DELAY 0xf3
#define PS2_RESET_DEVICE 0xff

#define KEYBOARD_SCANCODE_1 0x1
#define KEYBOARD_SCANCODE_2 0x2
#define KEYBOARD_SCANCODE_3 0x3
#define KEYBOARD_RATE_30HZ 0x0
#define KEYBOARD_DELAY_250MS 0x0

#define PS2_CONTROLLER_TEST_SUCCESS 0x55

#define KEYBOARD_MAX_QUEUE_LEN 0x400

#define NUM_CODES 89
#define NUM_EXT_CODES 94

#define NUM_CHAR_KEYS 64
#define NUM_CONTROL_KEYS 32

#define IS_CONTROL_KEY 0x40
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
#define KEY_NP_ASTERISK 0x34
#define KEY_NP_PLUS 0x35
#define KEY_NP_0 0x36
#define KEY_NP_1 0x37
#define KEY_NP_2 0x38
#define KEY_NP_3 0x39
#define KEY_NP_4 0x3a
#define KEY_NP_5 0x3b
#define KEY_NP_6 0x3c
#define KEY_NP_7 0x3d
#define KEY_NP_8 0x3e
#define KEY_NP_9 0x3f
// #define KEY_NP_ENTER 0x40

#define CKEY_ESC 0x40
#define CKEY_F1 0x41
#define CKEY_F2 0x42
#define CKEY_F3 0x43
#define CKEY_F4 0x44
#define CKEY_F5 0x45
#define CKEY_F6 0x46
#define CKEY_F7 0x47
#define CKEY_F8 0x48
#define CKEY_F9 0x49
#define CKEY_F10 0x4a
#define CKEY_F11 0x4b
#define CKEY_F12 0x4c
#define CKEY_SCROLL_LOCK 0x4d
#define CKEY_INSERT 0x4e
#define CKEY_HOME 0x4f
#define CKEY_PAGE_UP 0x50
#define CKEY_NUM_LOCK 0x51
#define CKEY_DELETE 0x52
#define CKEY_END 0x53
#define CKEY_PAGE_DOWN 0x54
#define CKEY_CAPS_LOCK 0x55
#define CKEY_LSHIFT 0x56
#define CKEY_RSHIFT 0x57
#define CKEY_LCTRL 0x58
#define CKEY_ALT 0x59
#define CKEY_APPS 0x5a
#define CKEY_RCTRL 0xb
#define CKEY_UP 0x5c
#define CKEY_DOWN 0x5d
#define CKEY_LEFT 0x5e
#define CKEY_RIGHT 0x5f

typedef struct {
  uint64_t chars_state;
  uint32_t control_state;
} keyboard_state_t;

void PS2_initialise();
uint8_t PS2_send_command(uint8_t command);
void PS2_send_command_no_resp(uint8_t command);
void PS2_set_controller_configuration(uint8_t new_config);
void PS2_send_device_command(uint8_t dev, uint8_t command, uint8_t resp_length);

void print_keyboard_state();
uint8_t key_pressed(uint8_t key);
char key_get_char(uint8_t key);
void update_keyboard_state(uint8_t key);

void keyboard_request_input();
void keyboard_halt_input();
void keyboard_enqueue(uint8_t key);
uint8_t keyboard_dequeue();

void keyboard_isr_handler();
