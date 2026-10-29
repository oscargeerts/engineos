#pragma once

#include <stdint.h>

#include "acpi.h"

#define IOAPIC_REGWIN_OFFSET 0x10

#define IOAPIC_REDTBL_OFFSET 0x10

typedef union {
    uint32_t raw;
    struct {
        uint32_t version:8;
        uint32_t:8;
        uint32_t max_redirection_entry:8;
        uint32_t:0;
    };
} ioapicver_t;

#define ioapicver ((ioapicver_t)ioapic_reg_read(1))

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

extern acpi_madt_ioapic_t* ioapic_info;

void ioapic_redtbl_mask_irq(size_t vector);
void ioapic_redtbl_unmask_irq(size_t vector);

void ioapic_write_redtbl_entry(size_t vector, ioredtbl_entry_t val);
ioredtbl_entry_t ioapic_read_redtbl_entry(size_t vector);

int ioapic_initialise(void* ioapic_info_ptr);
