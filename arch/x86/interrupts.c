#include <stddef.h>
#include <stdint.h>

#include "interrupts.h"
#include "gdt.h"
#include "io.h"

#include "../../kernel/debug.h"
#include "../../kernel/kernel.h"
#include "../../kernel/print.h"

static void PIC_disable();
static void PIC_remap();

// arch/x86/idt.asm
extern void (*ISR_table[IDT_MAX_INTERUPTS])();

__attribute__((aligned(IDT_ALIGNMENT))) static idt_entry_t idt[IDT_MAX_INTERUPTS];

void IDT_set_ISR(uint8_t vector, void (*handler)()) {
    uint64_t offset = (uint64_t)handler;

    idt[vector] = (idt_entry_t){
        .segment_selector = GDT_KERNEL_CS_SEGMENT,
        .gate_type = IDT_GATE_TYPE_INTERRUPT,
        .p = 1,

        .offset_low = offset & 0xffff,
        .offset_mid = offset >> 16 & 0xffff,
        .offset_high = offset >> 32,
    };
}

void IDT_initialise() {
    kernel_log("IDT: Initialising.");

    for (int v = 0; v < 48; v++) {
        IDT_set_ISR(v, ISR_table[v]);
    }

    PIC_remap();
    PIC_disable();

    idtr_t idtr = {sizeof(idt) - 1, &idt};
    __asm__ volatile("lidt %0; sti"::"m"(idtr));

    kernel_log("IDT: Initialised.");
}

static void PIC_disable() {
    outb(PIC1_DATA, 0xff);
    outb(PIC2_DATA, 0xff);

    kernel_log("PIC: Disabled.");
}

static void PIC_remap() {
	outb(PIC1_COMMAND, ICW1_INIT | ICW4_PRESENT);
	outb(PIC2_COMMAND, ICW1_INIT | ICW4_PRESENT);

	outb(PIC1_DATA, PIC1_OFFSET);
	outb(PIC2_DATA, PIC2_OFFSET);

	outb(PIC1_DATA, 1 << CASCADE_IRQ);
	outb(PIC2_DATA, 1 << CASCADE_IRQ);

    outb(PIC1_DATA, ICW4_8086);
    outb(PIC2_DATA, ICW4_8086);

    kernel_log("PIC: IRQs remapped (P1: %d; P2: %d; Cascade: %d)", PIC1_OFFSET, PIC2_OFFSET, CASCADE_IRQ);
}

void PIC_mask(uint8_t IRQ_line) {
    uint8_t port = IRQ_line < 8 ? PIC1_DATA : PIC2_DATA;
    uint8_t mask = inb(port) | (1 << (IRQ_line & 0x7));
    outb(port, mask);

    kernel_log("PIC: Line %d masked.", IRQ_line);
}

void PIC_unmask(uint8_t IRQ_line) {
    uint8_t port = IRQ_line < 8 ? PIC1_DATA : PIC2_DATA;
    uint8_t mask = inb(port) ^ (1 << (IRQ_line & 0x7));
    outb(port, mask);

    kernel_log("PIC: Line %d unmasked.", IRQ_line);
}

void PIC_send_EOI(uint8_t IRQ_line) {
    if (IRQ_line > 7) outb(PIC2_COMMAND, PIC_EOI);
    outb(PIC1_COMMAND, PIC_EOI);
}

__attribute__((noreturn)) void placeholder_handler(uint64_t vector, uint64_t err) {
#if QEMU
    kp_printf("\nFATAL: Unhandled exception %d\nError code: %x\n", vector, err);
#endif
    kernel_log("FATAL: Unhandled exception %d.  Error code: %x", vector, err);
    (void)(vector);
    (void)err;

    die();
}

__attribute__((noreturn)) void placeholder_handler_no_error_code(uint64_t vector) {
#if QEMU
    kp_printf("\nFATAL: Unhandled exception %d\n", vector);
#endif
    kernel_log("FATAL: Unhandled exception %d", vector);
    (void)vector;

    die();
}

void IRQ_placeholder_handler(uint8_t vector) {
#if QEMU
    kp_printf("WARNING: Unhandled IRQ %d\n", vector);
#endif
    kernel_log("WARNING: Unhandled IRQ %d", vector);

    PIC_send_EOI(vector - PIC1_OFFSET);
}

__attribute__((noreturn)) void DF_handler(uint64_t err) {
#if QEMU
    kp_printf("\nFATAL: Double fault.\nError code: %x", err);
#endif
    kernel_log("FATAL: Double fault.  Error code: %x", err);
    (void)err;

    die();
}
