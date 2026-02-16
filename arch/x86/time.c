#include <stdint.h>

#include "time.h"
#include "interrupts.h"
#include "io.h"

#include "../../kernel/print.h"

volatile uint64_t system_clock_ms = 0;
volatile uint64_t system_clock_frac_ms = 0;
volatile uint64_t countdown_ms = 0;

void PIT_initialise() {
    kernel_log("PIT: Initialising system clock.");
    outb(PIT_MODE_COMMAND_REGISTER, PIT_CHANNEL_0 | PIT_LO_HI_BYTE | PIT_MODE_2 | PIT_FMT_16_BIT);

    uint16_t divisor = PIT_FREQ_HZ / PIT_TARGET_FREQ_HZ;
    outb(0x40, divisor & 0xff);
    outb(0x40, divisor>>8 & 0xff);

    PIC_unmask(PIT_IRQ_LINE);

    kernel_log("PIT: System clock initialised.");
}

void sleep_ms(uint64_t ms) {
    countdown_ms = ms;
    while (countdown_ms) {};
    return;
}

void PIT_isr_handler() {
    uint64_t frac_ms = PIT_MS_FRAC;
    __asm__ volatile("add %0, %2; adc %1, %3" 
                    :"=m"(system_clock_frac_ms), "=m"(system_clock_ms)
                    :"r"(frac_ms), "i"(0)
                    :"cc");

    if (countdown_ms) countdown_ms--;

    send_PIC_EOI(PIT_IRQ_LINE);
}
