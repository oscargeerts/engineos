#pragma once

#include <stdint.h>

#include "acpi.h"

typedef struct __attribute__((packed)) {
    uint32_t reg;
    uint32_t rsvd[3];
} lapic_reg_t;

typedef struct __attribute__((packed)) {
    union {
        uint32_t reg1;
        struct __attribute__((packed)) {
            uint32_t vector:8;
            uint32_t delivery_mode:3;
            uint32_t logical_dest:1;
            uint32_t phase:1;
            uint32_t rsvd:1;
            uint32_t clear_init_deassert:1;
            uint32_t set_init_deassert:1;
            uint32_t dest_type:3;
            uint32_t rsvd2:12;
        };
    };
    uint32_t rsvd3[3];

    union {
        uint32_t reg2;
        struct __attribute__((packed)) {
            uint32_t rsvd4:24;
            uint32_t ap_id:8;
        };
    };

    uint32_t rsvd5[3];
} lapic_icr_t;

typedef struct __attribute__((packed)) {
    uint64_t rsvd1[4];
    lapic_reg_t id;
    lapic_reg_t version;
    uint64_t rsvd2[8];
    lapic_reg_t tpr;
    lapic_reg_t apr;
    lapic_reg_t ppr;

    lapic_reg_t eoi;

    lapic_reg_t rrd;
    lapic_reg_t ldr;
    lapic_reg_t dfr;
    lapic_reg_t sivr;

    lapic_reg_t isr[8];
    lapic_reg_t tmr[8];

    lapic_reg_t error_status;

    lapic_reg_t rsvd3[6];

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

    lapic_reg_t rsvd4[4];

    lapic_reg_t timer_div_config;

    lapic_reg_t rsvd[5];
} lapic_regs_t;

int lapic_initialise(acpi_madt_t* madt);
