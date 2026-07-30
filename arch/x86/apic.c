#include <stddef.h>

#include "apic.h"
#include "acpi.h"
#include "asm.h"
#include "gdt.h"
#include "interrupts.h"
#include "time.h"
#include "vmm.h"

#include "../../kernel/debug.h"

extern void ap_trampoline();

static inline size_t lapic_id() {
    uint32_t eax, ebx, ecx, edx;
    cpuid(1, &eax, &ebx, &ecx, &edx);
    return ebx >> 24;
}

void ap_start() {
    static volatile size_t aps_done = 0;
    static volatile paddr_t cr3 = 0;

    size_t id = lapic_id();
    aps_done |= 1 << id;
    spin_while(aps_done != 0xffff);

    if (id == 0) {
        __asm__ volatile("mov rax, cr3" : "=a"(cr3));
        kernel_log("APIC: Initialised all APs.");
        return;
    } else {
        spin_while(!cr3);
        __asm__ volatile("mov cr3, rax" :: "a"(cr3));
        GDT_initialise();
    }

    for(;;) __asm__ volatile("hlt");
}

int lapic_initialise(volatile lapic_regs_t* lapic_regs, acpi_madt_lapic_t* lapic) {
    kernel_log("APIC: Initialising Local APIC %d", lapic->apic_id);

    if (lapic->apic_id == lapic_regs->id.reg) {
        lapic_regs->sivr.reg = (lapic_sivr_t){.reg.spurious_int_vector = 0xff, .reg.apic_enable = 1}.reg;
        lapic_regs->tpr.reg = 0;
        return 0;
    }

    lapic_regs->icr2.ap_id = lapic->apic_id;
    lapic_regs->icr1 = (lapic_icr1_t){.delivery_mode = LAPIC_DELIVERY_INIT, .init_deassert = INIT_NO_DEASSERT};
    sleep_us(100);
    spin_while(lapic_regs->rrd.reg >> 12 & 1);

    paddr_t vector = get_paddr_kernel(ap_trampoline) >> 12;
    for (size_t i = 0; i < 2; i++) {
        lapic_regs->icr2.ap_id = lapic->apic_id;
        lapic_regs->icr1 = (lapic_icr1_t){.vector = vector, .delivery_mode = LAPIC_DELIVERY_SIPI, .init_deassert = INIT_NO_DEASSERT};
        sleep_us(200);
        spin_while(lapic_regs->rrd.reg >> 12 & 1);
    }

    return 0;
}
