#include <stdint.h>

#include "ps2.h"

#include "../kernel/debug.h"
#include "../kernel/memory.h"
#include "../kernel/print.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/interrupts.h"
#include "../arch/x86/time.h"

#include "../shell/shell.h"

static uint8_t PS2_send_command(uint8_t command);
static void PS2_send_command_no_resp(uint8_t command);
static void PS2_set_controller_configuration(uint8_t new_config);
static void PS2_send_device_command(uint8_t dev, uint8_t command, uint8_t resp_length);

static void print_keyboard_state();
static uint8_t key_pressed(uint8_t key);
static void update_keyboard_state(uint8_t key);

static void keyboard_enqueue(uint8_t key);

static const uint8_t keys[NUM_CODES] = {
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

static const uint8_t ext_keys[NUM_EXT_CODES] = {
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_ENTER, CKEY_RCTRL, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_FORWARDSLASH, KEY_NONE, KEY_NONE, 
    CKEY_ALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, CKEY_HOME, 
    CKEY_UP, CKEY_PAGE_UP, KEY_NONE, CKEY_LEFT, KEY_NONE, CKEY_RIGHT, KEY_NONE, CKEY_END, 
    CKEY_DOWN, CKEY_PAGE_DOWN, CKEY_INSERT, CKEY_DELETE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, 
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, CKEY_APPS
};

static const char* key_idx_to_str[64] = {"`", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "BACKSPACE", "TAB", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "\\", "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "ENTER", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "SPACE", "/", "*", "+", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
static const char* ckey_idx_to_str[32] = {"ESC", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "SCROLL_LOCK", "INSERT", "HOME", "PAGE_UP", "NUM_LOCK", "DELETE", "END", "PAGE_DOWN", "CAPS_LOCK", "LSHIFT", "RSHIFT", "LCTRL", "ALT", "APPS", "RCTRL", "UP", "DOWN", "LEFT", "RIGHT"};

static keyboard_state_t keyboard_state = {0, 0};

static uint8_t keyboard_queue[KEYBOARD_MAX_QUEUE_LEN];
static uint8_t accept_keyboard_input = 0;

int PS2_initialise() {
    kernel_log("PS2: Initialising.");

    PS2_send_command_no_resp(PS2_DISABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_DISABLE_SECOND_PORT);

    PS2_set_controller_configuration(0b01000111);

    uint8_t status = PS2_send_command(PS2_TEST_CONTROLLER);
    errorif(status != PS2_CONTROLLER_TEST_SUCCESS, -1, "PS2: ERROR: PS2 controller test failed with status %x", status);
    status = PS2_send_command(PS2_TEST_FIRST_PORT);
    errorif(status != 0, -1, "PS2: ERROR: PS2 port 1 test failed with status %x", status);
    status = PS2_send_command(PS2_TEST_SECOND_PORT);
    errorif(status != 0, -1, "PS2: ERROR: PS2 port 2 test failed with status %x", status);

    PS2_send_command_no_resp(PS2_ENABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_ENABLE_SECOND_PORT);

    PS2_send_device_command(1, PS2_RESET_DEVICE, 2);
    PS2_send_device_command(2, PS2_RESET_DEVICE, 2);

    PS2_send_device_command(1, KEYBOARD_ENABLE_SCANNING, 1);

    PS2_send_device_command(1, KEYBOARD_SET_RATE_DELAY, 1);
    PS2_send_device_command(1, KEYBOARD_RATE_30HZ | KEYBOARD_DELAY_250MS, 1);

    PIC_unmask(KEYBOARD_IRQ_LINE);
    kernel_log("PS2: Keyboard initialised.");
    //PIC_unmask(MOUSE_IRQ_LINE);

    return 0;
}

static uint8_t PS2_send_command(uint8_t command) {
    outb(PS2_COMMAND, command);
    while (!(inb(PS2_COMMAND)&1)) __asm__ volatile("pause":::"memory");
    return inb(PS2_DATA);
}

static void PS2_send_command_no_resp(uint8_t command) {
    outb(PS2_COMMAND, command);
}

static void PS2_set_controller_configuration(uint8_t new_config) {
    PS2_send_command_no_resp(PS2_WRITE_CONFIGURATION);
    PS2_send_command_no_resp(new_config);

    kernel_log("PS2: Configuration set to %x.", new_config);
}

static void PS2_send_device_command(uint8_t dev, uint8_t command, uint8_t resp_length) {
    if (dev == 2) PS2_send_command_no_resp(PS2_WRITE_SECOND_PORT);

    outb(PS2_DATA, command);
    for (uint8_t i = 0; i < resp_length; i++) {
        while (!(inb(PS2_COMMAND)&1)) __asm__ volatile("pause":::"memory");
        (void)inb(PS2_DATA);
    }
}

static void print_keyboard_state() {
    __asm__ volatile("cli");

    kp_printf("Chars: ");
    for (int i = 0; i < 64; i++) {
        if (keyboard_state.chars_state >> i & 1) kp_printf(key_idx_to_str[i]);
    }

    kp_printf("\nControl: ");
    for (int i = 0; i < 64; i++) {
        if (keyboard_state.control_state >> i & 1) kp_printf(ckey_idx_to_str[i]);
    }

    kp_printf("\n");

    __asm__ volatile("sti");
}

static uint8_t key_pressed(uint8_t key) {
    uint8_t is_control_key = key & IS_CONTROL_KEY;

    if (is_control_key) return keyboard_state.control_state >> (key & 0x3f) & 1;

    return keyboard_state.chars_state >> key & 1;
}

char key_get_char(uint8_t key) {
    static __attribute__ ((nonstring)) char key_char[2*NUM_CHAR_KEYS] = "\0`1234567890-=\b\tqwertyuiop[]\\asdfghjkl;'\nzxcvbnm,./ /*+0123456789~!@#$%^&*()_+\b\tQWERTYUIOP{}|ASDFGHJKL:\"\nZXCVBNM<>? /*0123456789";
    
    if (key & IS_CONTROL_KEY) return '\0';

    if (key_pressed(CKEY_LSHIFT) || key_pressed(CKEY_RSHIFT)) key += NUM_CHAR_KEYS;

    return key_char[key];
}


static void update_keyboard_state(uint8_t key) {
    uint8_t is_control_key = key & IS_CONTROL_KEY;
    uint8_t released = key & KEY_RELEASED;

    if (key == CKEY_CAPS_LOCK) {
        if (released) return;
        keyboard_state.control_state ^= 1U << (key & 0x3f);
        return;
    }
    
    if (is_control_key) {
        if (released) {
            keyboard_state.control_state &= ~(1U << (key & 0x3f));
        } else {
            keyboard_state.control_state |= 1U << (key & 0x3f);
        }
    } else {
        if (released) {
            keyboard_state.chars_state &= ~(1ULL << key);
        } else {
            keyboard_state.chars_state |= 1ULL << key;
        }
    }
}

void keyboard_request_input() {
    accept_keyboard_input = 1;
    kernel_log("PS2: Keyboard input requested.");
}

void keyboard_halt_input() {
    accept_keyboard_input = 0;
    kernel_log("PS2: Keyboard input halted.");
}

static void keyboard_enqueue(uint8_t key) {
    static uint64_t key_enqueue_idx = 0;

    if (accept_keyboard_input == 0) return;
    if (key == KEY_NONE) return;

    keyboard_queue[key_enqueue_idx] = key;
    key_enqueue_idx = (key_enqueue_idx + 1) % KEYBOARD_MAX_QUEUE_LEN;
}

uint8_t keyboard_dequeue() {
    static uint64_t key_dequeue_idx = 0;

    if (accept_keyboard_input == 0) return KEY_NONE;

    uint8_t key = keyboard_queue[key_dequeue_idx];

    if (key != KEY_NONE) {
        keyboard_queue[key_dequeue_idx] = KEY_NONE;
        key_dequeue_idx = (key_dequeue_idx + 1) % KEYBOARD_MAX_QUEUE_LEN;
    }

    return key;
}

void keyboard_ISR() {
    static volatile uint8_t is_multibyte_scancode = 0;

    uint8_t scancode = inb(PS2_DATA);

    if (scancode == 0xfa) goto end;
    if (scancode == 0xe0) {is_multibyte_scancode = 1; goto end;}

    uint8_t offset = scancode & 0x7f;
    uint8_t key = is_multibyte_scancode ? ext_keys[offset] : keys[offset];
    uint8_t is_released = scancode >> 7;

    if (key == KEY_NONE) goto end;
    if (is_released) key |= KEY_RELEASED;

    update_keyboard_state(key);
    keyboard_enqueue(key);

    is_multibyte_scancode = 0;
end:
    PIC_send_EOI(KEYBOARD_IRQ_LINE);
    return;
}
