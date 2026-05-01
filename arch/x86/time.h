#pragma once

#include <stdint.h>

#define PIT_IRQ_LINE 0

#define PIT_CH0_DATA 0x40
#define PIT_CH1_DATA 0x41
#define PIT_CH2_DATA 0x42
#define PIT_MODE_COMMAND_REGISTER 0x43

#define PIT_CHANNEL_0 (0x0<<6)
#define PIT_ACCESS_LO_HI_BYTE (0x3<<4)
#define PIT_MODE_RATE_GENERATOR (0x2<<1)
#define PIT_FMT_16_BIT 0x0

#define PIT_FREQ_HZ (3579545/3)
#define PIT_TARGET_FREQ_HZ 1000

// 0.99984774601241219205234185 as 64 bit fixed point 
#define PIT_MS_FRAC 0xfff6059a1a459fb0

extern volatile uint64_t system_clock_ms;

void PIT_initialise();
void sleep_ms(uint64_t ms);
void __attribute__((naked)) PIT_ISR();
