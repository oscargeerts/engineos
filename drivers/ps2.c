#include <stdint.h>

#include "ps2.h"

#include "../kernel/debug.h"
#include "../kernel/device.h"
#include "../kernel/macros.h"
#include "../kernel/memory.h"
#include "../kernel/print.h"

#include "../arch/x86/asm.h"
#include "../arch/x86/apic.h"
#include "../arch/x86/ioapic.h"
#include "../arch/x86/idt.h"
#include "../arch/x86/vmm.h"

static uint8_t PS2_send_command(uint8_t command);
static void PS2_send_command_no_resp(uint8_t command);
static void PS2_set_controller_configuration(uint8_t new_config);
static void PS2_send_device_command(uint8_t dev, uint8_t command, uint8_t resp_length);

static void print_keyboard_state();
static void update_keyboard_state(uint8_t key);

static void keyboard_enqueue(uint8_t key);

bool PS2_is_initialised = false;

static const uint8_t keys[NUM_CODES] = {
    KEY_NONE, KEY_ESC, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, 
    KEY_7, KEY_8, KEY_9, KEY_0, KEY_MINUS, KEY_EQUALS, KEY_BACKSPACE, KEY_TAB,
    KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I,
    KEY_O, KEY_P, KEY_OPEN_SQUARE_BRACKET, KEY_CLOSE_SQUARE_BRACKET, KEY_ENTER, KEY_LCTRL, KEY_A, KEY_S,
    KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L, KEY_SEMICOLON,
    KEY_APOSTROPHE, KEY_BACKTICK, KEY_LSHIFT, KEY_BACKSLASH, KEY_Z, KEY_X, KEY_C, KEY_V,
    KEY_B, KEY_N, KEY_M, KEY_COMMA, KEY_FULL_STOP, KEY_FORWARDSLASH, KEY_RSHIFT, KEY_NP_ASTERISK,
    KEY_LALT, KEY_SPACEBAR, KEY_CAPS_LOCK, KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5,
    KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_NUM_LOCK, KEY_SCROLL_LOCK, KEY_NP_7,
    KEY_NP_8, KEY_NP_9, KEY_NP_MINUS, KEY_NP_4, KEY_NP_5, KEY_NP_6, KEY_NP_PLUS, KEY_NP_1,
    KEY_NP_2, KEY_NP_3, KEY_NP_0, KEY_NP_FULL_STOP, KEY_NONE, KEY_NONE, KEY_NONE, KEY_F11,
    KEY_F12
};

static const uint8_t ext_keys[NUM_EXT_CODES] = {
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NP_ENTER, KEY_RCTRL, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NP_FORWARDSLASH, KEY_NONE, KEY_NONE,
    KEY_RALT, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_HOME,
    KEY_UP, KEY_PAGE_UP, KEY_NONE, KEY_LEFT, KEY_NONE, KEY_RIGHT, KEY_NONE, KEY_END,
    KEY_DOWN, KEY_PAGE_DOWN, KEY_INSERT, KEY_DELETE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE,
    KEY_NONE, KEY_APPS, KEY_NONE, KEY_NONE, KEY_NONE, KEY_APPS
};

static const char* key_idx_to_str[NUM_KEYS] = {"\0", "`", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "BACKSPACE", "TAB", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "\\", "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "ENTER", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "SPACE", "/", "*", "-", "+", "NP_ENTER", ".", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "ESC", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12", "PRINT_SCREEN", "SCROLL_LOCK", "PAUSE_BREAK", "INSERT", "HOME", "PAGE_UP", "NUM_LOCK", "DELETE", "END", "PAGE_DOWN", "CAPS_LOCK", "LSHIFT", "RSHIFT", "LCTRL", "SUPER", "LALT", "RALT", "FN", "APPS", "RCTRL", "UP", "DOWN", "LEFT", "RIGHT"};

extern char __start_dev_keyboard_text, __stop_dev_keyboard_text;
extern char __start_dev_keyboard_data, __stop_dev_keyboard_data;
extern char __start_dev_keyboard_rodata, __stop_dev_keyboard_rodata;

static dev_section_t sections[KEYBOARD_NUM_DEVICE_SECTIONS];

static __attribute__((section("dev_keyboard_rodata"), nonstring)) const char key_char_table[2*NUM_CHAR_KEYS] =
        "\0`1234567890-=\b\tqwertyuiop[]\\asdfghjkl;'\nzxcvbnm,./ /*-+\n.0123456789"
        "\0~!@#$%^&*()_+\b\tQWERTYUIOP{}|ASDFGHJKL:\"\nZXCVBNM<>? /*-+\n.0123456789";
static __attribute__((section("dev_keyboard_data"))) key_state_t keyboard_state[NUM_KEYS];
static __attribute__((section("dev_keyboard_data"))) uint8_t keyboard_queue[KEYBOARD_MAX_QUEUE_LEN];
static __attribute__((section("dev_keyboard_data"))) size_t keyboard_queue_tail;
static __attribute__((section("dev_keyboard_data"))) uint8_t keyboard_accept_input;

keyboard_t __attribute__((section("dev_keyboard_data"))) keyboard = {
    .key_char_table = key_char_table,

    .state = keyboard_state,
    .queue = keyboard_queue,
    .queue_tail = &keyboard_queue_tail,
    .accept_keyboard_input = &keyboard_accept_input,

    .key_get_char = key_get_char,
    .keyboard_dequeue = keyboard_dequeue
};

void __attribute__((interrupt, target("general-regs-only"))) keyboard_ISR(isr_stack_frame_t* stack_frame) {
    static volatile uint8_t is_multibyte_scancode = 0;
    (void)stack_frame;

    ps2_key_scancode_t scancode = {.raw = inb(PS2_DATA)};

    if (scancode.raw == 0xfa) goto eoi;
    if (scancode.raw == 0xe0) {is_multibyte_scancode = 1; goto eoi;}

    uint8_t key = is_multibyte_scancode ? ext_keys[scancode.key] : keys[scancode.key];

    if (key == KEY_NONE) goto eoi;
    if (scancode.is_released) key |= KEY_RELEASED;

    update_keyboard_state(key);
    keyboard_enqueue(key);

    is_multibyte_scancode = 0;
eoi:
    lapic_send_eoi();
}

int PS2_initialise(void*) {
    kernel_log("PS2: Initialising.");

    PS2_send_command_no_resp(PS2_DISABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_DISABLE_SECOND_PORT);

    PS2_set_controller_configuration(0b01000111);

    uint8_t status = PS2_send_command(PS2_TEST_CONTROLLER);
    errorif(status != PS2_CONTROLLER_TEST_SUCCESS, return -1, "PS2: ERROR: PS2 controller test failed with status %x", status);
    status = PS2_send_command(PS2_TEST_FIRST_PORT);
    errorif(status != 0, return -1, "PS2: ERROR: PS2 port 1 test failed with status %x", status);
    status = PS2_send_command(PS2_TEST_SECOND_PORT);
    errorif(status != 0, return -1, "PS2: ERROR: PS2 port 2 test failed with status %x", status);

    PS2_send_command_no_resp(PS2_ENABLE_FIRST_PORT);
    PS2_send_command_no_resp(PS2_ENABLE_SECOND_PORT);

    PS2_send_device_command(1, PS2_RESET_DEVICE, 2);
    PS2_send_device_command(2, PS2_RESET_DEVICE, 2);

    PS2_send_device_command(1, KEYBOARD_ENABLE_SCANNING, 1);

    PS2_send_device_command(1, KEYBOARD_SET_RATE_DELAY, 1);
    PS2_send_device_command(1, KEYBOARD_RATE_30HZ | KEYBOARD_DELAY_250MS, 1);

    ioapic_redtbl_unmask_irq(KEYBOARD_IRQ_LINE);
    //ioapic_redtbl_unmask_irq(MOUSE_IRQ_LINE);

    kernel_log("PS2: Keyboard initialised.");
    PS2_is_initialised = true;
    return 0;
}

static uint8_t PS2_send_command(uint8_t command) {
    outb(PS2_COMMAND, command);
    spin_while (!(inb(PS2_COMMAND)&1));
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
        spin_while (!(inb(PS2_COMMAND)&1));
        (void)inb(PS2_DATA);
    }
}

static void print_keyboard_state() {
    __asm__ volatile("cli");

    kp_printf("Keys: ");
    for (int i = 0; i < NUM_KEYS; i++) {
        if (!keyboard.state[i].pressed) continue;
        kp_printf("%s ", key_idx_to_str[i]);
    }
    kp_printf("\n");

    __asm__ volatile("sti");
}

static void update_keyboard_state(uint8_t key) {
    uint8_t was_pressed = (key & KEY_RELEASED) == 0;
    key &= ~(KEY_RELEASED);

    if (key == KEY_CAPS_LOCK || key == KEY_NUM_LOCK || key == KEY_SCROLL_LOCK) {
        if (was_pressed) keyboard.state[key].pressed ^= 1;
        return;
    }

    keyboard.state[key].pressed = was_pressed;
}

static void keyboard_enqueue(uint8_t key) {
    static uint64_t key_enqueue_idx = 0;

    if (keyboard.accept_keyboard_input == 0) return;
    if (key == KEY_NONE) return;

    keyboard.queue[key_enqueue_idx] = key;
    key_enqueue_idx = (key_enqueue_idx + 1) % KEYBOARD_MAX_QUEUE_LEN;
}

keyboard_t* map_dev_keyboard() {
    sections[0] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_keyboard_text),
        .num_pages = ((size_t)&__stop_dev_keyboard_text - (size_t)&__start_dev_keyboard_text) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.p = 1, .us = 1},
    };
    sections[1] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_keyboard_data),
        .num_pages = ((size_t)&__stop_dev_keyboard_data - (size_t)&__start_dev_keyboard_data) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.p = 1, .rw = 1, .us = 1},
    };
    sections[2] = (dev_section_t){
        .base = get_paddr_kernel(&__start_dev_keyboard_rodata),
        .num_pages = ((size_t)&__stop_dev_keyboard_rodata - (size_t)&__start_dev_keyboard_rodata) / PAGE_SIZE_4KB,
        .flags = (pt_entry_t){.p = 1, .us = 1},
    };

    return (keyboard_t*)map_device(sections, KEYBOARD_NUM_DEVICE_SECTIONS, (void**)&keyboard, sizeof(keyboard));
}

void unmap_dev_keyboard(keyboard_t* kb) {
    return unmap_device((void**)kb, sizeof(keyboard_t), sections, KEYBOARD_NUM_DEVICE_SECTIONS);
}

__attribute__((section("dev_keyboard_text"))) char key_get_char(keyboard_t* kb, uint8_t key) {
    if (IS_CKEY(key)) return '\0';

    if (kb->state[KEY_LSHIFT].pressed ||
        kb->state[KEY_RSHIFT].pressed ||
        kb->state[KEY_CAPS_LOCK].pressed)
        key += NUM_CHAR_KEYS;

    return kb->key_char_table[key];
}

__attribute__((section("dev_keyboard_text"))) uint8_t keyboard_dequeue(keyboard_t* kb) {
    if (*kb->accept_keyboard_input == 0) return KEY_NONE;

    uint8_t key = kb->queue[*kb->queue_tail];

    if (key != KEY_NONE) {
        kb->queue[*kb->queue_tail] = KEY_NONE;
        *kb->queue_tail = (*kb->queue_tail + 1) % KEYBOARD_MAX_QUEUE_LEN;
    }

    return key;
}
