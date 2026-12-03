#pragma once

#include <stddef.h>
#include <stdint.h>

#include "../../../drivers/usb/hid_keys.h"

#define USB_HID_BOOT_NUM_KEYS 6

#define KEYBOARD_MAX_QUEUE_LEN 0x400

typedef struct {
    usb_keyboard_boot_report_t event;

    bool caps_lock;
    bool num_lock;
    bool scroll_lock;
} kb_state_t;

typedef struct keyboard keyboard_t;
struct keyboard {
    const char* key_char_table;
    const char* key_char_table_shift;

    usb_keyboard_boot_report_t* queue;
    kb_state_t* state;

    size_t* queue_tail;
    bool* accept_keyboard_input;

    char (*key_get_char)(keyboard_t* kb, uint8_t code);
    usb_keyboard_boot_report_t (*keyboard_dequeue)(keyboard_t* kb);
};

keyboard_t* map_keyboard();
void unmap_keyboard(keyboard_t* keyboard);
