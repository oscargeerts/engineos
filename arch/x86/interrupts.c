#include <stddef.h>
#include <stdint.h>

#include "interrupts.h"
#include "io.h"

#include "../../kernel/debug.h"
#include "../../kernel/kernel.h"
#include "../../kernel/memory.h"
#include "../../kernel/print.h"

static void IDT_set_handler(idt_entry_t* entry, void* handler_ptr, uint8_t attr);
static void PIC_disable();
static void PIC_remap();

__attribute__((aligned(0x10))) static idt_entry_t idt[256];

// See idt.asm
extern void* isr_stub_table[48];

static void IDT_set_handler(idt_entry_t* entry, void* handler_ptr, uint8_t attr) {
    uint64_t handler = (uint64_t)handler_ptr;

    *entry = (idt_entry_t){
        .isr_low = handler & 0xffff,
        .kernel_cs = GDT_CS_OFFSET,
        .ist = 0,
        .attributes = attr,
        .isr_mid = handler >> 16 & 0xffff,
        .isr_high = handler >> 32,
        .reserved = 0,
    };
}

void IDT_load() {
    kernel_log("IDT: Loading.");

    for (int v = 0; v < 48; v++) {
        IDT_set_handler(idt + v, isr_stub_table[v], 0x8e);
    }

    PIC_remap();
    PIC_disable();

    idtr_t idtr = {sizeof(idt) - 1, &idt};
    __asm__ volatile("lidt %0; sti"::"m"(idtr));

    kernel_log("IDT: Loaded.");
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

__attribute__((noreturn)) void exception_no_err_handler(uint64_t vector) {
    kp_printf("\nFATAL: unhandled exception %d\n", vector);
    kernel_log("FATAL: unhandled exception %d", vector);

    die();
}

__attribute__((noreturn)) void exception_err_handler(uint64_t vector, uint64_t err) {
    kp_printf("\nFATAL: unhandled exception %d\nError code: %x\n", vector, err);
    kernel_log("FATAL: unhandled exception %d.  Error code: %x", vector, err);

    die();
}

__attribute__((noreturn)) void double_fault_handler(uint64_t err) {
    kp_printf("\nFATAL: Double fault.\nError code: %x", err);
    kernel_log("FATAL: Double fault.  Error code: %x", err);

    die();
}

void irq_placeholder_handler(uint8_t vector) {
    kp_printf("WARNING: unhandled IRQ %d\n", vector);
    kernel_log("WARNING: unhandled IRQ %d", vector);

    PIC_send_EOI(vector - PIC1_OFFSET);
}
