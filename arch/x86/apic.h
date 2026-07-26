#pragma once

#include <stdint.h>

#include "acpi.h"

#define LAPIC_DELIVERY_INIT 5
#define LAPIC_DELIVERY_SIPI 6

typedef struct {
    uint32_t pml4t;
    uint32_t gdtr;
} ap_info_t;

typedef struct {
    uint32_t reg;
    uint32_t:32;
    uint32_t:32;
    uint32_t:32;
} lapic_reg_t;

typedef struct {
    union {
        uint32_t raw;
        struct {
            uint32_t vector:8;
            uint32_t delivery_mode:3;
            uint32_t logical_dest:1;
            uint32_t phase:1;
            uint32_t:1;
            uint32_t clear_for_init_deassert:1;
            uint32_t set_for_init_deassert:1;
            uint32_t dest_type:3;
            uint32_t:12;
        };
    } reg1;

    uint32_t:32;
    uint32_t:32;
    uint32_t:32;

    union {
        uint32_t raw;
        struct {
            uint32_t:24;
            uint32_t ap_id:8;
        };
    } reg2;

    uint32_t:32;
    uint32_t:32;
    uint32_t:32;
} lapic_icr_t;

typedef struct {
    union {
        uint32_t raw;
        struct {
            uint32_t spurious_int_vector:8;
            uint32_t apic_enable:1;
            uint32_t:3;
            uint32_t eoi_no_broadcast:1;
            uint32_t:19;
        };
    } reg;

    uint32_t:32;
    uint32_t:32;
    uint32_t:32;
} lapic_sivr_t;

typedef struct {
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;

    lapic_reg_t id;
    lapic_reg_t version;

    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;

    lapic_reg_t tpr;
    lapic_reg_t apr;
    lapic_reg_t ppr;

    lapic_reg_t eoi;

    lapic_reg_t rrd;
    lapic_reg_t ldr;
    lapic_reg_t dfr;
    lapic_sivr_t sivr;

    lapic_reg_t isr[8];
    lapic_reg_t tmr[8];
    lapic_reg_t irr[8];

    lapic_reg_t error_status;

    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;

    lapic_reg_t lvt_cmci;

    lapic_icr_t icr;

    lapic_reg_t lvt_timer;
    lapic_reg_t lvt_thermal_sensors;
    lapic_reg_t lvt_perf_monitor;
    lapic_reg_t lvt_lint0;
    lapic_reg_t lvt_lint1;
    lapic_reg_t lvt_error;

    lapic_reg_t timer_init_count;
    lapic_reg_t timer_curr_count;

    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;

    lapic_reg_t timer_div_config;

    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
    uint64_t:64;
} lapic_regs_t;

extern uint16_t ap_info_paddr;

void ap_info_initialise();

int lapic_initialise(volatile lapic_regs_t* lapic_regs, volatile acpi_madt_lapic_t* lapic);
