#pragma once

#include <stdint.h>

#include "idt.h"
#include "msr.h"

#include "../../kernel/debug.h"
#include "../../kernel/macros.h"

#include "../../drivers/pci.h"

#define MAX_LAPICS 64

#define X2APIC_ENABLED 0x400
#define XAPIC_ENABLED 0x800

#define KVM_HC_KICK_CPU 5
#define KVM_HC_SEND_IPI 10

#define X2APIC_REG_MSR(reg) (MSR_X2APIC_BASE + (offsetof(lapic_regs_t, reg) >> 4))

#if X2APIC_TRACE
#define x2apic_read(reg) ({ \
    kernel_log("X2APIC: Reading "#reg " (MSR %x)", X2APIC_REG_MSR(reg)); \
    rdmsr(X2APIC_REG_MSR(reg)); \
})
#define x2apic_write(reg, val) do { \
    kernel_log("X2APIC: Writing %x to "#reg " (MSR %x)", val, X2APIC_REG_MSR(reg)); \
    wrmsr(X2APIC_REG_MSR(reg), val); \
} while (0)
#else
#define x2apic_read(reg) rdmsr(X2APIC_REG_MSR(reg))
#define x2apic_write(reg, val) wrmsr(X2APIC_REG_MSR(reg), val)
#endif

typedef enum : uint64_t {
    NONE = 0b00,
    SELF = 0b01,
    ALL = 0b10,
    ALL_NON_SELF = 0b11,
} lapic_dest_shorthand_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t priority_subclass:4;
        uint32_t priority:4;
        uint32_t:0;
    };
} lapic_tpr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t:12;
        uint32_t delivery_status:1;
        uint32_t:0;
    };
} lapic_rrd_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t spurious_vector:8;
        uint32_t apic_enable:1;
        uint32_t:3;
        uint32_t eoi_no_broadcast:1;
        uint32_t:0;
    };
} lapic_sivr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t vector:8;
        uint32_t delivery_mode:3;
        uint32_t logical_dest:1;
        uint32_t phase:1;
        uint32_t:1;
        uint32_t init_deassert:2;
        uint32_t dest_shorthand:3;
        uint32_t:0;
    };
} lapic_icr1_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t:24;
        uint32_t ap_id:8;
    };
} lapic_icr2_t;

typedef union {
   uint64_t raw;
   struct {
        uint64_t vector:8;

        enum : uint64_t {
            FIXED = 0b000,
            LOWEST_PRIORITY = 0b001,
            SMI = 0b010,
            NMI = 0b100,
            INIT = 0b101,
            SIPI = 0b110,
            EXTINT = 0b111,
        } delivery_mode:3;

        enum : uint64_t {
            PHYSICAL = 0,
            LOGICAL = 1,
        } destination_mode:1;

        uint64_t:2;

        enum : uint64_t {
            DEASSERT = 0,
            ASSERT = 1,
        } level:1;

        enum : uint64_t {
            EDGE = 0,
            LEVEL = 1,
        } trigger_mode:1;

        uint64_t:2;

        lapic_dest_shorthand_t dest_shorthand:2;

        uint64_t:12;
        uint64_t ap_id:32;
   };
} lapic_icr_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t vector:8;
        uint32_t:4;
        uint32_t delivery_status:1;
        uint32_t:3;
        uint32_t mask:1;

        enum : uint32_t {
            ONE_SHOT = 0b00,
            PERIODIC = 0b01,
            TSC_DEADLINE = 0b10,
        } timer_mode:2;

        uint32_t:0;
    };
} lapic_lvt_timer_t;

typedef union {
    uint32_t raw;
    struct {
        uint32_t vector:8;
        uint32_t delivery_mode:3;
        uint32_t:1;
        uint32_t delivery_status:1;
        uint32_t polarity:1;
        uint32_t remote_irr:1;
        uint32_t trigger_mode:1;
        uint32_t mask:1;
        uint32_t:0;
    };
} lapic_lvt_lint_t;

typedef enum : uint32_t {
    DIVIDE_BY_2 = 0b0000,
    DIVIDE_BY_4 = 0b0001,
    DIVIDE_BY_8 = 0b0010,
    DIVIDE_BY_16 = 0b0011,
    DIVIDE_BY_32 = 0b1000,
    DIVIDE_BY_64 = 0b1001,
    DIVIDE_BY_128 = 0b1010,
    DIVIDE_BY_1 = 0b1011,
} lapic_tcdr_t;

#define lapic_reg(type_and_name) union { \
    struct {pad_bytes(16);}; \
    type_and_name; \
}

typedef struct __attribute__((packed)) {
    pad_bytes(0x20);

    lapic_reg(uint32_t id);
    lapic_reg(uint32_t version);

    pad_bytes(0x40);

    lapic_reg(uint32_t tpr);
    lapic_reg(uint32_t apr);
    lapic_reg(uint32_t ppr);

    lapic_reg(uint32_t eoi);

    lapic_reg(lapic_rrd_t rrd);
    lapic_reg(uint32_t ldr);
    lapic_reg(uint32_t dfr);
    lapic_reg(lapic_sivr_t sivr);

    _BitInt(256) isr;
    pad_bytes(0x60);
    _BitInt(256) tmr;
    pad_bytes(0x60);
    _BitInt(256) irr;
    pad_bytes(0x60);

    lapic_reg(uint32_t error_status);

    pad_bytes(0x60);

    lapic_reg(uint32_t lvt_cmci);

    lapic_reg(lapic_icr1_t icr);

    lapic_reg(lapic_icr2_t icr2);

    lapic_reg(lapic_lvt_timer_t lvt_timer);
    lapic_reg(uint32_t lvt_thermal_sensors);
    lapic_reg(uint32_t lvt_perf_monitor);
    lapic_reg(lapic_lvt_lint_t lvt_lint0);
    lapic_reg(lapic_lvt_lint_t lvt_lint1);
    lapic_reg(uint32_t lvt_error);

    lapic_reg(uint32_t icnt);
    lapic_reg(uint32_t ccnt);

    pad_bytes(0x40);

    lapic_reg(lapic_tcdr_t tcdr);

    pad_bytes(0x50);
} lapic_regs_t;

bool all_aps_initialised();
bool no_aps_initialised();

void __attribute__((noreturn)) ap_start();

int lapics_initialise(uint8_t lapics[], size_t num_lapics);

void x2apic_send_ipi(size_t lapic_id, uint8_t vector);
void x2apic_broadcast_ipi(uint8_t vector, lapic_dest_shorthand_t dest);
void x2apic_install_msi_x_interrupt(volatile msi_x_table_entry_t* entry, size_t vector);
void x2apic_send_eoi();

void timer_interrupt_handler(isr_stack_frame_t* stack_frame);
void x2apic_set_timer(size_t cycles);
