#pragma once
#include <stddef.h>
#include "stdint.h"

#include "kernel.h"
#include "memory.h"
#include "io.h"

#define IDT_MAX_INTERUPTS 0x100
#define GDT_CS_OFFSET 0x8

#define PIC1_COMMAND 0x20
#define PIC1_DATA 0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA 0xA1

#define PIC1_OFFSET 0x20
#define PIC2_OFFSET 0x28

#define PIC_EOI 0x20

#define ICW1_INIT 0x10
#define ICW4_PRESENT 0x01
#define ICW4_8086 0x01

#define CASCADE_IRQ 2

typedef struct {
	uint16_t    isr_low;
	uint16_t    kernel_cs;
	uint8_t	    ist;
	uint8_t     attributes;
	uint16_t    isr_mid;
	uint32_t    isr_high;
	uint32_t    reserved;
} __attribute__((packed)) idt_entry_t;

typedef struct {
	uint16_t	limit;
	uint64_t	base;
} __attribute__((packed)) idtr_t;

__attribute__((noreturn)) void exception_no_err_handler(uint64_t vector);
__attribute__((noreturn)) void exception_err_handler(uint64_t vector, uint64_t err);
void irq_placeholder_handler(uint64_t vector);

void idt_set_handler(uint8_t id, void* handler_ptr, uint8_t attr);

void IDT_initialise();

void PIC_disable();
void PIC_remap();
void PIC_mask(uint8_t IRQ_line);
void PIC_unmask(uint8_t IRQ_line);
void send_PIC_EOI(uint8_t IRQ_line);

void page_fault_handler(uint64_t err);
__attribute__((noreturn)) void double_fault_handler(uint64_t err);
