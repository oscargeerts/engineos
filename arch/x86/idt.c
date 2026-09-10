#include <stddef.h>

#include "interrupts.h"
#include "registers.h"
#include "vmm.h"

#define ISR_stub(vector) \
static void __attribute__((naked, used)) ISR_stub##vector(void){ \
    __asm__ volatile ( \
        "mov rdi, %0;" \
        "pop rsi;" \
        "call placeholder_handler;" \
        "iretq;" \
        :: "i"(vector) \
    ); \
} _Static_assert(1)

#define ISR_stub_no_error_code(vector) \
static void __attribute__((naked, used)) ISR_stub##vector(void){ \
    __asm__ volatile( \
        "mov rdi, %0;" \
        "call placeholder_handler_no_error_code;" \
        "iretq;" \
        :: "i"(vector) \
    ); \
} _Static_assert(1)

#define IRQ_ISR_placeholder_stub(vector) \
static void __attribute__((naked, used)) IRQ_ISR_stub##vector(void) { \
    __asm__ volatile ( \
        "mov rdi, %0;" \
        "call IRQ_placeholder_handler;" \
        "iretq;" \
        :: "i"(vector) \
    ); \
} _Static_assert(1)

ISR_stub_no_error_code(0); // Division error
ISR_stub_no_error_code(1); // Debug
ISR_stub_no_error_code(2); // Non-maskable Interrupt
ISR_stub_no_error_code(3); // Breakpoint
ISR_stub_no_error_code(4); // Overflow
ISR_stub_no_error_code(5); // Bound Range Exceeded
ISR_stub_no_error_code(6); // Invalid Opcode
ISR_stub_no_error_code(7); // Device Not Available

static void __attribute__((naked, used)) ISR_DF_stub() {
    __asm__ volatile(
        "pop rdi;"
        "call DF_handler;"
        "iretq;"
    );
}

ISR_stub_no_error_code(9); // Coprocessor Segment Overrun
ISR_stub(10); // Invalid TSS
ISR_stub(11); // Segment Not Present
ISR_stub(12); // Stack-Segment Fault
ISR_stub(13); // General Protection Fault

static void __attribute__((naked, used)) ISR_PF_stub() {
    __asm__ volatile(
        "pop rdi;"
        "call PF_handler;"
        "iretq;"
    );
}

ISR_stub_no_error_code(15); // Reserved
ISR_stub_no_error_code(16); // x87 Floating-Point Exception
ISR_stub(17); // Alignment Check
ISR_stub_no_error_code(18); // Machine Check
ISR_stub_no_error_code(19); // SIMD Floating-Point Exception
ISR_stub_no_error_code(20); // Virtualization Exception
ISR_stub_no_error_code(21); // Control Protection Exception
ISR_stub_no_error_code(22); // Reserved
ISR_stub_no_error_code(23); // Reserved
ISR_stub_no_error_code(24); // Reserved
ISR_stub_no_error_code(25); // Reserved
ISR_stub_no_error_code(26); // Reserved
ISR_stub_no_error_code(27); // Reserved
ISR_stub_no_error_code(28); // Hypervisor Injection Exception
ISR_stub_no_error_code(29); // VMM Communication Exception
ISR_stub(30); // Security Exception
ISR_stub_no_error_code(31); // Reserved

IRQ_ISR_placeholder_stub(0); // PIT

static void __attribute__((naked, used)) IRQ_ISR_keyboard_stub() {
    for_all_gp_regs(push_gp_reg);
    __asm__ volatile("call keyboard_ISR;");
    for_all_gp_regs(pop_gp_reg);
    __asm__ volatile("iretq");
}

IRQ_ISR_placeholder_stub(2); // Cascade line (never used, interrupt)
IRQ_ISR_placeholder_stub(3); // COM2
IRQ_ISR_placeholder_stub(4); // COM1
IRQ_ISR_placeholder_stub(5); // LPT2
IRQ_ISR_placeholder_stub(6); // Floppy disk
IRQ_ISR_placeholder_stub(7); // LPT1 / Spurious IRQ
IRQ_ISR_placeholder_stub(8); // CMOS real-time clock
IRQ_ISR_placeholder_stub(9); // Free (Peripherals/Legacy SCSI/NIC)
IRQ_ISR_placeholder_stub(10); // Free (Peripherals/Legacy SCSI/NIC)
IRQ_ISR_placeholder_stub(11); // Free (Peripherals/Legacy SCSI/NIC)
IRQ_ISR_placeholder_stub(12); // PS2 mouse
IRQ_ISR_placeholder_stub(13); // FPU / Coprocessor / Inter-processor
IRQ_ISR_placeholder_stub(14); // Primary ATA Hard Disk
IRQ_ISR_placeholder_stub(15); // Secondary ATA Hard Disk

void (*ISR_table[IDT_MAX_INTERUPTS])() = {
    ISR_stub0, // Division error
    ISR_stub1, // Debug
    ISR_stub2, // Non-maskable Interrupt
    ISR_stub3, // Breakpoint
    ISR_stub4, // Overflow
    ISR_stub5, // Bound Range Exceeded
    ISR_stub6, // Invalid Opcode
    ISR_stub7, // Device Not Available
    ISR_DF_stub, // Double Fault
    ISR_stub9 , // Coprocessor Segment Overrun
    ISR_stub10, // Invalid TSS
    ISR_stub11, // Segment Not Present
    ISR_stub12, // Stack-Segment Fault
    ISR_stub13, // General Protection Fault
    ISR_PF_stub, // Page fault
    ISR_stub15, // Reserved
    ISR_stub16, // x87 Floating-Point Exception
    ISR_stub17, // Alignment Check
    ISR_stub18, // Machine Check
    ISR_stub19, // SIMD Floating-Point Exception
    ISR_stub20, // Virtualization Exception
    ISR_stub21, // Control Protection Exception
    ISR_stub22, // Reserved
    ISR_stub23, // Reserved
    ISR_stub24, // Reserved
    ISR_stub25, // Reserved
    ISR_stub26, // Reserved
    ISR_stub27, // Reserved
    ISR_stub28, // Hypervisor Injection Exception
    ISR_stub29, // VMM Communication Exception
    ISR_stub30, // Security Exception
    ISR_stub31, // Reserved
    IRQ_ISR_stub0, // PIT
    IRQ_ISR_keyboard_stub, // Keyboard interupt
    IRQ_ISR_stub2, // Cascade line (never used, interrupt)
    IRQ_ISR_stub3, // COM2
    IRQ_ISR_stub4, // COM1
    IRQ_ISR_stub5, // LPT2
    IRQ_ISR_stub6, // Floppy disk
    IRQ_ISR_stub7, // LPT1 / Spurious IRQ
    IRQ_ISR_stub8, // CMOS real-time clock
    IRQ_ISR_stub9, // Free (Peripherals/Legacy SCSI/NIC)
    IRQ_ISR_stub10, // Free (Peripherals/Legacy SCSI/NIC)
    IRQ_ISR_stub11, // Free (Peripherals/Legacy SCSI/NIC)
    IRQ_ISR_stub12, // PS2 mouse
    IRQ_ISR_stub13, // FPU / Coprocessor / Inter-processor
    IRQ_ISR_stub14, // Primary ATA Hard Disk
    IRQ_ISR_stub15, // Secondary ATA Hard Disk
};
