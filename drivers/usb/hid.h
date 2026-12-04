#pragma once

#include <stdint.h>

#include "hid_keys.h"
#include "usb.h"

#include <engineos/keyboard.h>

#define KEYBOARD_NUM_DEVICE_SECTIONS 3

extern bool usb_kbd_initialised;
extern size_t kb_slot, kb_endpoint;
extern keyboard_t keyboard;

void usb_handle_keyboard_event(usb_keyboard_boot_report_t event);

void usb_queue_keyboard_buf_trb();
int usb_initialise_keyboard(int port, usb_interface_descriptor_t* kb_intr);

void keyboard_request_input();
void keyboard_halt_input();

char key_get_char(keyboard_t* kb, uint8_t key);

usb_keyboard_boot_report_t keyboard_dequeue(keyboard_t* kb);

keyboard_t* map_dev_keyboard();
void unmap_dev_keyboard(keyboard_t* kb);
