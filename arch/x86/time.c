#include <stdint.h>

#include "time.h"
#include "interrupts.h"
#include "io.h"

#include "../../kernel/print.h"

volatile uint64_t system_clock_ms = 0;
volatile uint64_t system_clock_frac_ms = 0;

void PIT_initialise() {
    kernel_log("PIT: Initialising system clock.");

    outb(PIT_MODE_COMMAND_REGISTER, PIT_CHANNEL_0 | PIT_ACCESS_LO_HI_BYTE | PIT_MODE_RATE_GENERATOR | PIT_FMT_16_BIT);

    uint16_t divisor = PIT_FREQ_HZ / PIT_TARGET_FREQ_HZ;
    outb(PIT_CH0_DATA, divisor & 0xff);
    outb(PIT_CH0_DATA, divisor >> 8);

    PIC_unmask(PIT_IRQ_LINE);

    kernel_log("PIT: System clock initialised.");
}

void sleep_ms(uint64_t ms) {
    uint64_t start = system_clock_ms;
    while (system_clock_ms < start + ms);
}

void PIT_isr_handler() {
    __asm__ volatile("add %0, %2; adc %1, %3" 
                    :"=m"(system_clock_frac_ms), "=m"(system_clock_ms)
                    :"r"(PIT_MS_FRAC), "i"(0)
                    :"cc");

    send_PIC_EOI(PIT_IRQ_LINE);
}
