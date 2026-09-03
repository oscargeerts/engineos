#include <stdint.h>

#include "ioapic.h"
#include "vmm.h"

#include "../../kernel/macros.h"

static void ioapic_reg_write(uint32_t offset, uint32_t val);
static uint32_t ioapic_reg_read(uint32_t offset);

static void* ioapic_base;

static volatile uint32_t* ioregsel;
static volatile uint32_t* ioregwin;

static void ioapic_reg_write(uint32_t offset, uint32_t val) {
    *ioregsel = offset;
    *ioregwin = val;
}

static uint32_t ioapic_reg_read(uint32_t offset) {
    *ioregsel = offset;
    return *ioregwin;
}

static void ioapic_write_redtbl_entry(size_t vector, ioredtbl_entry_t val) {
    ioapic_reg_write(IOAPIC_REDTBL_OFFSET + 2 * vector, val.raw);
    ioapic_reg_write(IOAPIC_REDTBL_OFFSET + 2 * vector + 1, val.raw >> 32);
}

static ioredtbl_entry_t ioapic_read_redtbl_entry(size_t vector) {
    size_t lo = ioapic_reg_read(IOAPIC_REDTBL_OFFSET + 2 * vector);
    size_t hi = ioapic_reg_read(IOAPIC_REDTBL_OFFSET + 2 * vector + 1);

    return (ioredtbl_entry_t)(hi << 32 | lo);
}

int ioapic_initialise(acpi_madt_ioapic_t* ioapic_info) {
    kernel_log("IOAPIC: Initialising...");

    ioapic_base = get_vaddr(ioapic_info->ioapic_addr);
    ioregsel = ioapic_base;
    ioregwin = ioapic_base + IOAPIC_REGWIN_OFFSET;

    for (int i = 0; i < 3; i++) {
        kernel_log("%x", ioapic_reg_read(i));
    }

    for (int i = 0; i < ioapicver.max_redirection_entry; i++) {
        kernel_log("%x", ioapic_read_redtbl_entry(i));
    }

    return 0;
}
