#include <stdint.h>

#include "print.h"
#include "interrupts.h"

#include "time.h"

volatile uint64_t system_clock_ms = 0;
volatile uint64_t system_clock_frac_ms = 0;
volatile uint64_t countdown_ms = 0;

void PIT_initialise() {
    __asm__ volatile("cli");
    outb(PIT_MODE_COMMAND_REGISTER, PIT_CHANNEL_0 | PIT_LO_HI_BYTE | PIT_MODE_2 | PIT_FMT_16_BIT);

    uint16_t divisor = PIT_FREQ_HZ / PIT_TARGET_FREQ_HZ;
    outb(0x40, divisor & 0xff);
    outb(0x40, divisor>>8 & 0xff);

    PIC_unmask(PIT_IRQ_LINE);
    __asm__ volatile("sti");
}

uint64_t fixed_frac(uint64_t numerator, uint64_t denominator) {
    return 0;
}

void PIT_isr_handler() {
    uint64_t frac_ms = PIT_MS_FRAC;
    __asm__ volatile("add %0, %2; adc %1, %3" 
                    :"=m"(system_clock_frac_ms), "=m"(system_clock_ms)
                    :"r"(frac_ms), "i"(0)
                    :"cc");
    send_PIC_EOI(PIT_IRQ_LINE);
}
