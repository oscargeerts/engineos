#include <stdint.h>

#include "lapic.h"
#include "acpi.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

static volatile lapic_regs_t* lregs = NULL;

int lapic_initialise(acpi_madt_t* madt) {
    kernel_log("LAPIC: Initialising.");

    lregs = get_vaddr(madt->lapic_paddr);
    lregs->sivr.reg |= 0x100;

    kernel_log("LAPIC: Parsing MADT fields...");
    volatile acpi_madt_field_hdr_t* curr = (void*)(madt + 1);
    for (; (uint64_t)curr < (uint64_t)madt + madt->hdr.length; curr = (void*)curr + curr->len) {
        if (curr->type != MADT_ENTRY_LAPIC) continue;

        volatile acpi_madt_lapic_t* lapic = (void*)curr;
        if (lapic->apic_id == lregs->id.reg) continue;

        lregs->icr.ap_id = lapic->apic_id;
        lregs->icr.reg1 = 0x4500;
        while (lregs->rrd.reg >> 12 & 1) __asm__ volatile("pause":::"memory");

        lregs->icr.ap_id = lapic->apic_id;
        lregs->icr.reg1 = 0x4600;
        while (lregs->rrd.reg >> 12 & 1) __asm__ volatile("pause":::"memory");

        //kernel_log("%d %d", lapic->apic_id, lapic->acpi_proc_id);
    }

    return 0;
}
