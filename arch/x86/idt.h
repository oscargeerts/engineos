#pragma once

#include <stdint.h>

#include "registers.h"

#define IDT_MAX_INTERRUPTS 0x100
#define IDT_ALIGNMENT 0x10

#define NMI_VECTOR 0x2
#define DF_VECTOR 0x8
#define GP_VECTOR 0xd
#define PF_VECTOR 0xe
#define MC_VECTOR 0x12

#define XHC_VECTOR 0x30
#define TIMER_VECTOR 0x38
#define AP_DIE_VECTOR 0xfe
#define SPURIOUS_VECTOR 0xff

#define PIC1_COMMAND 0x21
#define PIC2_COMMAND 0xa1

#define PIC1_OFFSET 0x20
#define PIC2_OFFSET 0x28

typedef struct {
    uint64_t rip;
    segment_selector_t cs;
    uint64_t rflags;
    uint64_t rsp;
    segment_selector_t ss;
} isr_stack_frame_t;

typedef union {
    void* raw;
    void (*isr)(isr_stack_frame_t* stack_frame, uint64_t err);
    void (*isr_no_err)(isr_stack_frame_t* stack_frame);
} isr_stub_t;

typedef union {
    uint64_t raw[2];
    struct {
        uint64_t offset_low:16;
        uint64_t segment_selector:16;
        uint64_t ist:3;
        uint64_t:5;

        enum : uint64_t {
            TASK_GATE = 0x5,
            INTERRUPT_GATE = 0xe,
            TRAP_GATE = 0xf,
        } gate_type:4;

        uint64_t zero:1;
        uint64_t dpl:2;
        uint64_t p:1;
        uint64_t offset_mid:16;

        uint64_t offset_high:32;
        uint64_t:0;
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

void IDT_set_ISR(isr_stub_t handler, size_t vector, size_t ist);
void IDT_initialise();
