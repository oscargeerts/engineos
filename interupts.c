#include <stddef.h>
#include "stdint.h"

#include "kernel.h"
#include "memory.h"
#include "io.h"
#include "print.h"

#include "interupts.h"

static idtr_t idtr;

__attribute((aligned(0x10))) static idt_entry_t idt[256];

extern void* isr_stub_table[32];

__attribute((noreturn)) void exception_no_err_handler(uint64_t vector) {
    tnewline();
    tputs("Fatal: unhandled exception\nVector: ");
    tprint_hex(vector);
    tnewline();
    die();
}

__attribute((noreturn)) void exception_err_handler(uint64_t vector, uint64_t err) {
    tnewline();
    tputs("Fatal: unhandled exception\nVector:     ");
    tprint_hex(vector);
    tputs("\nError code: ");
    tprint_hex(err);
    die();
}

void idt_set_handler(uint8_t id, void* handler_ptr, uint8_t attr) {
    uint64_t handler = (uint64_t)handler_ptr;

    idt_entry_t* idt_entry = &idt[id];

	idt_entry->isr_low = handler & 0xffff;
	idt_entry->kernel_cs = GDT_CS_OFFSET;
	idt_entry->ist = 0;
	idt_entry->attributes = attr;
	idt_entry->isr_mid = handler >> 16 & 0xffff;
	idt_entry->isr_high = handler >> 32;
	idt_entry->reserved = 0;

    return;
}

void idt_init() {
    idtr.base = (uint64_t)&idt;
    idtr.limit = sizeof(idt)-1;

    for (int v = 0; v < 32; v++) {
        idt_set_handler(v, isr_stub_table[v], 0x8e);
    }

    PIC_disable();

    __asm__ volatile("lidt %0; sti"::"m"(idtr));
}

void PIC_disable() {
    outb(PIC1_DATA, 0xff);
    outb(PIC2_DATA, 0xff);
}

void PIC_mask(uint8_t IRQ_line) {
    uint8_t port = IRQ_line < 8 ? PIC1_DATA : PIC2_DATA;
    uint8_t mask = inb(port) | (1 << (IRQ_line & 0x7));
    outb(port, mask);
}

void PIC_unmask(uint8_t IRQ_line) {
    uint8_t port = IRQ_line < 8 ? PIC1_DATA : PIC2_DATA;
    uint8_t mask = inb(port) ^ (1 << (IRQ_line & 0x7));
    outb(port, mask);
}

void page_fault_handler(uint64_t err) {
    tnewline();
    tputs("Page fault.\nVirtual address: ");

    volatile uint64_t vaddress = 0;
    __asm__ volatile("mov %0, cr2;":"=r"(vaddress));
    tprint_hex(vaddress);
    
    tputs("\nError code:      ");
    tprint_hex(err);
    
    //map_vaddress(vaddress);

    tnewline();
    die();
}

__attribute((noreturn)) void double_fault_handler(uint64_t err) {
    tnewline();

    tputs("Fatal: Double fault.\nError code: ");
    tprint_hex(err);

    die();
}


