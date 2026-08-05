#pragma once

#include <stdint.h>

#include "acpi.h"

#include "asm.h"

#include "../../kernel/macros.h"

#define MSR_LAPIC_BASE 0x1b

#define INIT_NO_DEASSERT 0b01
#define INIT_DEASSERT 0b10

#define LAPIC_DELIVERY_INIT 5
#define LAPIC_DELIVERY_SIPI 6

#define LAPIC_REG(type_and_name) type_and_name; pad_bytes(12)

typedef union {
    uint32_t raw;
    struct {
        uint32_t vector:8;
        uint32_t delivery_mode:3;
        uint32_t logical_dest:1;
        uint32_t phase:1;
        uint32_t:1;
        uint32_t init_deassert:2;
        uint32_t dest_type:3;
        uint32_t:12;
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
    uint32_t raw;
    struct {
        uint32_t spurious_int_vector:8;
        uint32_t apic_enable:1;
        uint32_t:3;
        uint32_t eoi_no_broadcast:1;
        uint32_t:19;
    };
} lapic_sivr_t;

typedef struct {
    pad_bytes(0x20);

    LAPIC_REG(uint32_t id);
    LAPIC_REG(uint32_t version);

    pad_bytes(0x40);

    LAPIC_REG(uint32_t tpr);
    LAPIC_REG(uint32_t apr);
    LAPIC_REG(uint32_t ppr);

    LAPIC_REG(uint32_t eoi);

    LAPIC_REG(uint32_t rrd);
    LAPIC_REG(uint32_t ldr);
    LAPIC_REG(uint32_t dfr);
    LAPIC_REG(lapic_sivr_t sivr);

    _BitInt(256) isr;
    pad_bytes(0x60);
    _BitInt(256) tmr;
    pad_bytes(0x60);
    _BitInt(256) irr;
    pad_bytes(0x60);

    LAPIC_REG(uint32_t error_status);

    pad_bytes(0x60);

    LAPIC_REG(uint32_t lvt_cmci);

    LAPIC_REG(lapic_icr1_t icr1);

    LAPIC_REG(lapic_icr2_t icr2);

    LAPIC_REG(uint32_t lvt_timer);
    LAPIC_REG(uint32_t lvt_thermal_sensors);
    LAPIC_REG(uint32_t lvt_perf_monitor);
    LAPIC_REG(uint32_t lvt_lint0);
    LAPIC_REG(uint32_t lvt_lint1);
    LAPIC_REG(uint32_t lvt_error);

    LAPIC_REG(uint32_t timer_init_count);
    LAPIC_REG(uint32_t timer_curr_count);

    pad_bytes(0x40);

    LAPIC_REG(uint32_t timer_div_config);

    pad_bytes(0x50);
} lapic_regs_t;

static inline size_t lapic_id() {
    uint32_t eax, ebx, ecx, edx;
    cpuid(1, &eax, &ebx, &ecx, &edx);
    return ebx >> 24;
}

static inline bool is_bsp() {
    return !!(MSR_read(MSR_LAPIC_BASE) & (1 << 8));
}

void ap_start();

int lapics_initialise(volatile lapic_regs_t* lapic_regs, uint8_t* lapic_ids, size_t num_lapics);
