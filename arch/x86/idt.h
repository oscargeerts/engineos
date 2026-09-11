#pragma once

#include <stdint.h>

#define IDT_MAX_INTERRUPTS 0x100
#define IDT_ALIGNMENT 0x10

#define IDT_GATE_TYPE_INTERRUPT 0xe
#define IDT_GATE_TYPE_TRAP 0xf

#define PIC1_OFFSET 0x20
#define PIC2_OFFSET 0x28

typedef struct {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
} isr_stack_frame_t;

typedef struct {
    uint64_t rip;
    uint64_t cs;
    uint64_t rflags;
    uint64_t rsp;
    uint64_t ss;
    uint64_t err;
} isr_err_stack_frame_t;

typedef union {
    void* raw;
    void (*isr)(isr_err_stack_frame_t* stack_frame);
    void (*isr_no_err)(isr_stack_frame_t* stack_frame);
} isr_stub_t;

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
    void* raw;
    struct {
        uint64_t low:16;
        uint64_t mid:16;
        uint64_t high:32;
    };
} isr_offset_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    idt_entry_t* base;
} idtr_t;

extern isr_stub_t ISR_stub_table[IDT_MAX_INTERRUPTS];

void IDT_set_ISR(uint8_t vector, isr_stub_t handler);
void IDT_initialise();
