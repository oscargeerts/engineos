#pragma once

#if PS2
#include <stdint.h>

#include "../arch/x86/idt.h"

#include <engineos/keyboard.h>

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

#define KEYBOARD_NUM_DEVICE_SECTIONS 3

typedef union {
    uint8_t raw;
    struct {
        uint8_t key:7;
        uint8_t is_released:1;
    };
} ps2_key_scancode_t;

extern keyboard_t keyboard;
extern bool PS2_is_initialised;

void PS2_request_input();
void PS2_halt_input();

int PS2_initialise(void*);

char key_get_char(keyboard_t* kb, uint8_t key);

uint8_t keyboard_dequeue(keyboard_t* kb);

void __attribute__((interrupt)) keyboard_ISR(isr_stack_frame_t* stack_frame);

keyboard_t* map_dev_keyboard();
void unmap_dev_keyboard(keyboard_t* kb);
#endif
