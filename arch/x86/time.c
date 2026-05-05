#include <stdint.h>

#include "time.h"
#include "interrupts.h"
#include "io.h"

#include "../../kernel/debug.h"

volatile uint64_t system_clock_ms = 0;
volatile uint64_t system_clock_frac_ms = 0;

void PIT_initialise() {
    kernel_log("PIT: Initialising system clock.");

    outb(PIT_MODE_COMMAND_REGISTER, PIT_CHANNEL_0 | PIT_ACCESS_LO_HI_BYTE | PIT_MODE_RATE_GENERATOR | PIT_FMT_16_BIT);

    uint16_t divisor = PIT_FREQ_HZ / PIT_TARGET_FREQ_HZ;
    outb(PIT_CH0_DATA, divisor & 0xff);
    outb(PIT_CH0_DATA, divisor >> 8);

    //PIC_unmask(PIT_IRQ_LINE);

    kernel_log("PIT: System clock initialised.");
}

void sleep_ms(uint64_t ms) {
    uint64_t start = system_clock_ms;
    while (system_clock_ms < start + ms) __asm__ volatile("pause":::"memory");
}

void __attribute__((naked)) PIT_ISR() {
    __asm__ volatile(
        "push rax\n\t"

        // Increment system clock
        "mov rax, %2\n\t"
        "add qword ptr %0, rax\n\t"
        "adc qword ptr %1, 0\n\t"

        // Send EOI
        "mov al, %3\n\t"
        "out %4, al\n\t"

        "pop rax\n\t"
        "iretq"

        : "=m"(system_clock_frac_ms), "=m"(system_clock_ms)
        : "i"(PIT_MS_FRAC), "i"(PIC_EOI), "i"(PIC1_COMMAND)
    );
}
