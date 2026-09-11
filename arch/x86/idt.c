#include <stddef.h>

#include "idt.h"
#include "gdt.h"
#include "registers.h"
#include "vmm.h"

#include "../../kernel/macros.h"
#include "../../kernel/panic.h"

#include "../../drivers/ps2.h"

#define ISR_stub(vector, name) \
static void __attribute__((interrupt, target("general-regs-only"))) ISR_stub##vector(isr_err_stack_frame_t* stack_frame) { \
    panic(name"\nError code: %d.", stack_frame->err); \
} _Static_assert(1)

#define ISR_stub_no_error_code(vector, name) \
static void __attribute__((interrupt, target("general-regs-only"))) ISR_stub##vector(isr_stack_frame_t* stack_frame) { \
    panic(name); \
} _Static_assert(1)

#define IRQ_ISR_placeholder_stub(vector, name) \
static void __attribute__((interrupt, target("general-regs-only"))) IRQ_ISR_stub##vector(isr_stack_frame_t* stack_frame) { \
    panic("Unhandled IRQ: "name); \
} _Static_assert(1)

__attribute__((aligned(IDT_ALIGNMENT))) static idt_entry_t idt[IDT_MAX_INTERRUPTS];

void IDT_set_ISR(uint8_t vector, isr_stub_t handler) {
    isr_offset_t offset = (isr_offset_t)handler.raw;

    idt[vector] = (idt_entry_t){
        .segment_selector = GDT_KERNEL_CS_SEGMENT,
        .gate_type = IDT_GATE_TYPE_INTERRUPT,
        .p = 1,

        .offset_low = offset.low,
        .offset_mid = offset.mid,
        .offset_high = offset.high
    };
}

void IDT_initialise() {
    kernel_log("IDT: Initialising.");

    for (int v = 0; v < 48; v++) {
        IDT_set_ISR(v, ISR_stub_table[v]);
    }

    idtr_t idtr = {sizeof(idt) - 1, idt};
    __asm__ volatile("lidt %0" :: "m"(idtr));

    kernel_log("IDT: Initialised.");
}

#pragma GCC push_options
#pragma GCC diagnostic push
#pragma GCC target("general-regs-only")
#pragma GCC diagnostic ignored "-Wunused-parameter"

ISR_stub_no_error_code(0, "Division error.");
ISR_stub_no_error_code(1, "Debug interrupt.");
ISR_stub_no_error_code(2, "Non-maskable Interrupt.");
ISR_stub_no_error_code(3, "Breakpoint.");
ISR_stub_no_error_code(4, "Overflow.");
ISR_stub_no_error_code(5, "Bound range exceeded.");
ISR_stub_no_error_code(6, "Invalid opcode.");
ISR_stub_no_error_code(7, "Device not available.");
ISR_stub(8, "Double fault.");
ISR_stub_no_error_code(9, "Coprocessor segment overrun.");
ISR_stub(10, "Invalid TSS.");
ISR_stub(11, "Segment not present.");
ISR_stub(12, "Stack-segment fault.");
ISR_stub(13, "General protection fault.");

static void __attribute__((interrupt, target("general-regs-only"))) ISR_PF_stub(isr_err_stack_frame_t* stack_frame) {
    PF_handler(stack_frame->err);
}

ISR_stub_no_error_code(15, "Reserved interrupt. (??)");
ISR_stub_no_error_code(16, "x86 floating-point exception.");
ISR_stub(17, "Alignment check.");
ISR_stub_no_error_code(18, "Machine check.");
ISR_stub_no_error_code(19, "SIMD floating-point exception.");
ISR_stub_no_error_code(20, "Virtualization exception.");
ISR_stub_no_error_code(21, "Control protection exception.");
ISR_stub_no_error_code(22, "Reserved interrupt. (??)");
ISR_stub_no_error_code(23, "Reserved interrupt. (??)");
ISR_stub_no_error_code(24, "Reserved interrupt. (??)");
ISR_stub_no_error_code(25, "Reserved interrupt. (??)");
ISR_stub_no_error_code(26, "Reserved interrupt. (??)");
ISR_stub_no_error_code(27, "Reserved interrupt. (??)");
ISR_stub_no_error_code(28, "Hypervisor injection exception.");
ISR_stub_no_error_code(29, "VMM communication exception.");
ISR_stub(30, "Security exception");
ISR_stub_no_error_code(31, "Reserved interrupt. (??)");

IRQ_ISR_placeholder_stub(0, "PIT");

static void __attribute__((interrupt, target("general-regs-only"))) IRQ_ISR_keyboard_stub(isr_stack_frame_t* stack_frame) {
    for_all_gp_regs(push_gp_reg);
    keyboard_ISR();
    for_all_gp_regs(pop_gp_reg);
}

IRQ_ISR_placeholder_stub(2, "Cascade line (??)");
IRQ_ISR_placeholder_stub(3, "COM2.");
IRQ_ISR_placeholder_stub(4, "COM1.");
IRQ_ISR_placeholder_stub(5, "LPT2.");
IRQ_ISR_placeholder_stub(6, "Floppy disk.");
IRQ_ISR_placeholder_stub(7, "LPT1 / Spurious IRQ.");
IRQ_ISR_placeholder_stub(8, "CMOS real-time clock.");
IRQ_ISR_placeholder_stub(9, "Free (Peripherals/Legacy SCSI/NIC) (??)");
IRQ_ISR_placeholder_stub(10, "Free (Peripherals/Legacy SCSI/NIC) (??)");
IRQ_ISR_placeholder_stub(11, "Free (Peripherals/Legacy SCSI/NIC) (??)");
IRQ_ISR_placeholder_stub(12, "PS2 mouse.");
IRQ_ISR_placeholder_stub(13, "FPU / Coprocessor / Inter-processor.");
IRQ_ISR_placeholder_stub(14, "Primary ATA hard disk.");
IRQ_ISR_placeholder_stub(15, "Secondary ATA hard disk.");

#pragma GCC diagnostic pop
#pragma GCC pop_options

isr_stub_t ISR_stub_table[IDT_MAX_INTERRUPTS] = {
    {.isr_no_err = ISR_stub0}, // Division error
    {.isr_no_err = ISR_stub1}, // Debug
    {.isr_no_err = ISR_stub2}, // Non-maskable Interrupt
    {.isr_no_err = ISR_stub3}, // Breakpoint
    {.isr_no_err = ISR_stub4}, // Overflow
    {.isr_no_err = ISR_stub5}, // Bound Range Exceeded
    {.isr_no_err = ISR_stub6}, // Invalid Opcode
    {.isr_no_err = ISR_stub7}, // Device Not Available
    {.isr = ISR_stub8}, // Double Fault
    {.isr_no_err = ISR_stub9}, // Coprocessor Segment Overrun
    {.isr = ISR_stub10}, // Invalid TSS
    {.isr = ISR_stub11}, // Segment Not Present
    {.isr = ISR_stub12}, // Stack-Segment Fault
    {.isr = ISR_stub13}, // General Protection Fault
    {.isr = ISR_PF_stub}, // Page fault
    {.isr_no_err = ISR_stub15}, // Reserved
    {.isr_no_err = ISR_stub16}, // x87 Floating-Point Exception
    {.isr = ISR_stub17}, // Alignment Check
    {.isr_no_err = ISR_stub18}, // Machine Check
    {.isr_no_err = ISR_stub19}, // SIMD Floating-Point Exception
    {.isr_no_err = ISR_stub20}, // Virtualization Exception
    {.isr_no_err = ISR_stub21}, // Control Protection Exception
    {.isr_no_err = ISR_stub22}, // Reserved
    {.isr_no_err = ISR_stub23}, // Reserved
    {.isr_no_err = ISR_stub24}, // Reserved
    {.isr_no_err = ISR_stub25}, // Reserved
    {.isr_no_err = ISR_stub26}, // Reserved
    {.isr_no_err = ISR_stub27}, // Reserved
    {.isr_no_err = ISR_stub28}, // Hypervisor Injection Exception
    {.isr_no_err = ISR_stub29}, // VMM Communication Exception
    {.isr = ISR_stub30}, // Security Exception
    {.isr_no_err = ISR_stub31}, // Reserved
    {.isr_no_err = IRQ_ISR_stub0}, // PIT
    {.isr_no_err = IRQ_ISR_keyboard_stub}, // Keyboard interupt
    {.isr_no_err = IRQ_ISR_stub2}, // Cascade line (never used)
    {.isr_no_err = IRQ_ISR_stub3}, // COM2
    {.isr_no_err = IRQ_ISR_stub4}, // COM1
    {.isr_no_err = IRQ_ISR_stub5}, // LPT2
    {.isr_no_err = IRQ_ISR_stub6}, // Floppy disk
    {.isr_no_err = IRQ_ISR_stub7}, // LPT1 / Spurious IRQ
    {.isr_no_err = IRQ_ISR_stub8}, // CMOS real-time clock
    {.isr_no_err = IRQ_ISR_stub9}, // Free (Peripherals/Legacy SCSI/NIC)
    {.isr_no_err = IRQ_ISR_stub10}, // Free (Peripherals/Legacy SCSI/NIC)
    {.isr_no_err = IRQ_ISR_stub11}, // Free (Peripherals/Legacy SCSI/NIC)
    {.isr_no_err = IRQ_ISR_stub12}, // PS2 mouse
    {.isr_no_err = IRQ_ISR_stub13}, // FPU / Coprocessor / Inter-processor
    {.isr_no_err = IRQ_ISR_stub14}, // Primary ATA Hard Disk
    {.isr_no_err = IRQ_ISR_stub15}, // Secondary ATA Hard Disk
};
