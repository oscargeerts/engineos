#pragma once

#include <stdint.h>

#include "print.h"
#include "io.h"
#include "memory.h"
#include "interrupts.h"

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

#define KEYBOARD_SCANCODE_3 0x3
#define KEYBOARD_RATE_30HZ 0x0
#define KEYBOARD_DELAY_250MS 0x0

#define PS2_CONTROLLER_TEST_SUCCESS 0x55

void PS2_initialise();
uint8_t PS2_send_command(uint8_t command);
void PS2_send_command_no_resp(uint8_t command);
void PS2_set_controller_configuration(uint8_t new_config);
void PS2_send_device_command(uint8_t dev, uint8_t command, uint8_t resp_length);
