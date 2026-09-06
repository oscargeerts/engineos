#pragma once

#include <stddef.h>
#include <stdint.h>

#define IDT_MAX_INTERUPTS 0x100
#define IDT_ALIGNMENT 0x10

#define IDT_GATE_TYPE_INTERRUPT 0xe
#define IDT_GATE_TYPE_TRAP 0xf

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

typedef union {
    uint64_t raw[2];
    struct {
        uint64_t offset_low:16;
        uint64_t segment_selector:16;
        uint64_t ist:3;
        uint64_t:5;
        uint64_t gate_type:4;
        uint64_t zero:1;
        uint64_t dpl:2;
        uint64_t p:1;
        uint64_t offset_mid:16;

        uint64_t offset_high:32;
        uint64_t:32;
    };
} idt_entry_t;

typedef union {
    void (*raw)();
    struct {
        uint64_t low:16;
        uint64_t mid:16;
        uint64_t high:32;
    };
} isr_offset_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    void* base;
} idtr_t;

void IDT_set_ISR(uint8_t vector, void (*handler_ptr)(void));

void IDT_initialise();

void PIC_mask(uint8_t IRQ_line);
void PIC_unmask(uint8_t IRQ_line);
void PIC_send_EOI(uint8_t IRQ_line);

void __attribute__((noreturn, used)) placeholder_handler(size_t vector, size_t err);
void __attribute__((noreturn, used)) placeholder_handler_no_error_code(size_t vector);
void __attribute__((used)) IRQ_placeholder_handler(uint8_t vector);

void __attribute__((noreturn, used)) DF_handler(uint64_t err);
