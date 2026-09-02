#pragma once

#include <stdint.h>

#include "acpi.h"

#include "../../kernel/macros.h"

#define IOAPIC_REGWIN_OFFSET 0x10

#define IOAPIC_REDTBL_OFFSET_BASE 0x10

typedef union {
    uint32_t raw;
    struct {
        uint32_t version:8;
        uint32_t:8;
        uint32_t max_redirection_entry:8;
        uint32_t:8;
    };
} ioapicver_t;

typedef union {
    uint64_t raw;
    struct {
        uint64_t vector:8;
        uint64_t delivery_mode:3;
        uint64_t destination_mode:1;
        uint64_t delivery_status:1;
        uint64_t pin_polarity:1;
        uint64_t remote_irr:1;
        uint64_t trigger_mode:1;
        uint64_t mask:1;
        uint64_t:39;
        uint64_t destination:8;
    };
} ioredtbl_entry_t;

typedef struct {
    uint32_t ioapicid;
    ioapicver_t ioapicver;
    uint32_t ioapicarb;

    pad_bytes(52);

    ioredtbl_entry_t ioredtbl[];
} ioapic_regs_t;

int ioapic_initialise(acpi_madt_ioapic_t* ioapic_info);
