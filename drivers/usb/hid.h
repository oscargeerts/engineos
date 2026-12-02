#pragma once

#include <stdint.h>

#include "usb.h"

#include "../../kernel/macros.h"

#define USB_HID_BOOT_NUM_KEYS 6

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

        pad_bytes(1);

        uint8_t keys[6];
    };
} usb_keyboard_boot_report_t;

typedef struct {
    size_t last_pressed_tsc;
    bool pressed;
    bool repeating;
} key_state_t;

extern size_t kb_slot, kb_endpoint;

void usb_handle_keyboard_event(usb_keyboard_boot_report_t event);

void usb_queue_keyboard_buf_trb();
int usb_initialise_keyboard(int port, usb_interface_descriptor_t* kb_intr);
