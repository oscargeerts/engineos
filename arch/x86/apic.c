#include <stddef.h>

#include "apic.h"
#include "acpi.h"
#include "asm.h"
#include "vmm.h"

#include "../../kernel/debug.h"
#include "../../kernel/memory.h"

extern void ap_trampoline();

static inline size_t lapic_id() {
    uint32_t eax, ebx, ecx, edx;
    cpuid(1, &eax, &ebx, &ecx, &edx);
    return ebx >> 24;
}

void ap_start() {
    static volatile size_t ap_done = 0;

    size_t id = lapic_id();
    spin_while(ap_done != (1ull << id) - 1);

    kernel_log("AP %d has arrived!", id);
    ap_done |= 1 << id;
    spin_while(ap_done != 0xffff);

    if (id == 0) return;

    spin_while(1);
}

int lapic_initialise(volatile lapic_regs_t* lapic_regs, volatile acpi_madt_lapic_t* lapic) {
    kernel_log("APIC: Initialising Local APIC %d", lapic->apic_id);

    if (lapic->apic_id == lapic_regs->id.reg) {
        lapic_regs->sivr.reg = (lapic_sivr_t){.reg.spurious_int_vector = 0xff, .reg.apic_enable = 1}.reg;
        lapic_regs->tpr.reg = 0;
        return 0;
    }

    paddr_t trampoline_vector = get_paddr_kernel(ap_trampoline) >> 12;

    lapic_regs->icr2.ap_id = lapic->apic_id;
    lapic_regs->icr1 = (lapic_icr1_t){
        .delivery_mode = LAPIC_DELIVERY_INIT,
        .clear_for_init_deassert = 1,
        .set_for_init_deassert = 0,
    };
    spin_while(lapic_regs->rrd.reg >> 12 & 1);

    lapic_regs->icr2.ap_id = lapic->apic_id;
    lapic_regs->icr1 = (lapic_icr1_t){
        .vector = trampoline_vector,
        .delivery_mode = LAPIC_DELIVERY_SIPI,
        .clear_for_init_deassert = 1,
        .set_for_init_deassert = 0,
    };
    spin_while(lapic_regs->rrd.reg >> 12 & 1);

    return 0;
}
