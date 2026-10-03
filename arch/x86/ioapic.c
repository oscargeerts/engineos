#include <stdint.h>

#include "ioapic.h"
#include "asm.h"
#include "idt.h"
#include "vmm.h"

#include "../../kernel/macros.h"

#include "../../drivers/ps2.h"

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

void ioapic_redtbl_mask_irq(size_t vector) {
    ioredtbl_entry_t entry = ioapic_read_redtbl_entry(vector);
    entry.mask = 1;
    ioapic_write_redtbl_entry(vector, entry);
}

void ioapic_redtbl_unmask_irq(size_t vector) {
    ioredtbl_entry_t entry = ioapic_read_redtbl_entry(vector);
    entry.mask = 0;
    ioapic_write_redtbl_entry(vector, entry);
}

int ioapic_initialise(acpi_madt_ioapic_t* ioapic_info) {
    kernel_log("IOAPIC: Initialising...");

    VMM_map_region(ioapic_info->ioapic_addr, PAGE_SIZE_4KB, VMM_PHYS_MEM_BASE, (pt_entry_t){.p = 1, .rw = 1, .pat1 = 1});
    ioapic_base = get_vaddr(ioapic_info->ioapic_addr);
    ioregsel = ioapic_base;
    ioregwin = ioapic_base + IOAPIC_REGWIN_OFFSET;

    ioredtbl_entry_t ps2_isr = (ioredtbl_entry_t){.vector = PIC1_OFFSET + KEYBOARD_IRQ_LINE, .mask = 1};
    ioapic_write_redtbl_entry(KEYBOARD_IRQ_LINE, ps2_isr);

    kernel_log("IOAPIC: Initialised.");
    return 0;
}
