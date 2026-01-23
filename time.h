#pragma once
#include <stdint.h>

#include "print.h"
#include "interrupts.h"

#define PIT_IRQ_LINE 0

#define PIT_MODE_COMMAND_REGISTER 0x43

#define PIT_CHANNEL_0 0x00
#define PIT_LO_HI_BYTE 0x30
#define PIT_MODE_2 0x04
#define PIT_FMT_16_BIT 0x00

#define PIT_FREQ_HZ (3579545/3)
#define PIT_TARGET_FREQ_HZ 1000

// 0.99984774601241219205234185 as 64 bit fixed point 
#define PIT_MS_FRAC 0xfff6059a1a459fb0

extern volatile uint64_t system_clock_ms;

void PIT_initialise();
void sleep_ms(uint64_t ms);
void PIT_isr_handler();
