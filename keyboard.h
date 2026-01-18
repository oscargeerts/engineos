#pragma once

#include <stdint.h>

#include "print.h"
#include "io.h"
#include "memory.h"
#include "interupts.h"

#define KEYBOARD_IRQ_LINE 2
#define PS2_DATA 0x60
#define PS2_COMMAND 0x64

#define PS2_READ_CONFIGURATION 0x20
#define PS2_WRITE_CONFIGURATION 0x21
#define PS2_TEST_CONTROLLER 0xaa
#define PS2_TEST_FIRST_PORT 0xab
#define PS2_TEST_SECOND_PORT 0xa9

void PS2_initialise();
uint8_t PS2_send_command(uint8_t command);
