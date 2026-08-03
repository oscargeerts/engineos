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

void ap_start() {
    static volatile paddr_t cr3 = 0;

    if (lapic_id() == 0) {
        __asm__ volatile("mov rax, cr3" : "=a"(cr3));
        kernel_log("APIC: Initialised all APs.");
        return;
    }

    spin_while(!cr3);
    __asm__ volatile("mov cr3, rax" :: "a"(cr3));
    GDT_initialise();

    for(;;) __asm__ volatile("hlt");
}

int lapic_initialise(volatile lapic_regs_t* lapic_regs, acpi_madt_lapic_t* lapic) {
    kernel_log("APIC: Initialising Local APIC %d", lapic->apic_id);

    if (lapic->apic_id == lapic_regs->id) {
        //lapic_regs->sivr = (lapic_sivr_t){.spurious_int_vector = 0xff, .apic_enable = 1};
        lapic_regs->tpr = 0;
        return 0;
    }

    lapic_regs->icr2.ap_id = lapic->apic_id;
    lapic_regs->icr1 = (lapic_icr1_t){.delivery_mode = LAPIC_DELIVERY_INIT, .init_deassert = INIT_NO_DEASSERT};
    sleep_us(100);
    spin_while(lapic_regs->rrd >> 12 & 1);

    paddr_t vector = get_paddr_kernel(ap_trampoline) >> 12;
    for (size_t i = 0; i < 2; i++) {
        lapic_regs->icr2.ap_id = lapic->apic_id;
        lapic_regs->icr1 = (lapic_icr1_t){.vector = vector, .delivery_mode = LAPIC_DELIVERY_SIPI, .init_deassert = INIT_NO_DEASSERT};
        sleep_us(200);
        spin_while(lapic_regs->rrd >> 12 & 1);
    }

    return 0;
}
